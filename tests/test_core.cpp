#include "audio/AudioChannel.h"
#include "core/Overlay.h"
#include "core/Project.h"
#include "core/Switcher.h"
#include "core/Registry.h"
#include "filters/BuiltinFilters.h"
#include "output/FfmpegOutput.h"
#include <QtTest>

using namespace promedia;

class CoreTests : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { registerBuiltinTypes(Registry::instance()); }

    void audioVolumeAndMute() {
        AudioChannel ch("test");
        QAudioFormat f;
        f.setSampleRate(48000); f.setChannelCount(2); f.setSampleFormat(QAudioFormat::Int16);
        QByteArray pcm(960 * 4, 0);
        auto* s = reinterpret_cast<qint16*>(pcm.data());
        for (int i = 0; i < 960 * 2; ++i) s[i] = 16384;           // 0.5
        ch.setVolume(0.5f);
        ch.pushRaw(pcm.constData(), pcm.size(), f);
        std::vector<float> out(480 * 2, 0.0f);
        ch.mixInto(out.data(), 480);
        QVERIFY(qAbs(out[0] - 0.25f) < 1e-3f);
        QVERIFY(qAbs(ch.peakLeft() - 0.25f) < 1e-3f);

        ch.setMuted(true);
        std::fill(out.begin(), out.end(), 0.0f);
        ch.mixInto(out.data(), 480);
        QCOMPARE(out[0], 0.0f);
    }

    void audioResamplesMonoFloat() {
        AudioChannel ch("rs");
        QAudioFormat f;
        f.setSampleRate(24000); f.setChannelCount(1); f.setSampleFormat(QAudioFormat::Float);
        QVector<float> mono(480, 0.25f);                          // 20 ms à 24 kHz -> ~960 trames à 48 kHz
        ch.pushRaw(reinterpret_cast<const char*>(mono.constData()), mono.size() * 4, f);
        ch.pushRaw(reinterpret_cast<const char*>(mono.constData()), mono.size() * 4, f);
        std::vector<float> out(480 * 2, 0.0f);
        ch.mixInto(out.data(), 480);
        QVERIFY(qAbs(out[0] - 0.25f) < 1e-3f);
        QVERIFY(qAbs(out[1] - 0.25f) < 1e-3f);                    // mono -> stéréo
        QVERIFY(qAbs(out[2 * 479] - 0.25f) < 1e-3f);
    }

    void audioSyncOffsetDelays() {
        AudioChannel ch("sync");
        ch.setSyncOffsetMs(50);
        QAudioFormat f;
        f.setSampleRate(48000); f.setChannelCount(2); f.setSampleFormat(QAudioFormat::Float);
        QVector<float> data(480 * 2, 0.5f);                       // 10 ms seulement
        ch.pushRaw(reinterpret_cast<const char*>(data.constData()), data.size() * 4, f);
        std::vector<float> out(480 * 2, 0.0f);
        ch.mixInto(out.data(), 480);
        QCOMPARE(out[0], 0.0f);                                   // tampon de retard pas encore plein : silence
    }

    void chromaKeyRemovesGreen() {
        ChromaKeyFilter key;
        key.setProps({});
        QImage img(2, 1, QImage::Format_ARGB32);
        img.setPixelColor(0, 0, QColor(0, 255, 0));
        img.setPixelColor(1, 0, QColor(200, 40, 40));
        const QImage out = key.apply(img);
        QVERIFY(out.pixelColor(0, 0).alpha() < 10);               // vert -> transparent
        QCOMPARE(out.pixelColor(1, 0).alpha(), 255);              // rouge -> conservé
    }

    void colorCorrectionIdentityIsNoop() {
        ColorCorrectionFilter f;
        f.setProps({});
        QImage img(4, 4, QImage::Format_ARGB32);
        img.fill(QColor(10, 20, 30));
        QCOMPARE(f.apply(img), img);
    }

    void projectRoundTrip() {
        Project p;
        auto src = Registry::instance().createSource("color", {{"width", 320}, {"height", 200}, {"color", "#ff112233"}}, "Fond");
        QVERIFY(src);
        auto item = std::make_shared<SceneItem>(src);
        item->x = 10; item->y = 20; item->w = 100; item->h = 50; item->sized = true;
        item->filters().append(Registry::instance().createFilter("mirror"));
        p.currentScene()->add(item);

        Project q;
        QVERIFY(q.fromJson(p.toJson(nullptr), nullptr));
        QCOMPARE(q.scenes.size(), 1);
        QCOMPARE(q.currentScene()->items.size(), 1);
        auto loaded = q.currentScene()->items[0];
        QCOMPARE(loaded->source()->name(), QString("Fond"));
        QCOMPARE(loaded->source()->prop("width").toInt(), 320);
        QCOMPARE(loaded->w, 100.0);
        QCOMPARE(loaded->filters().size(), 1);
        QCOMPARE(loaded->image().size(), QSize(320, 200));
    }

    void switcherCutSwapsProgramAndPreview() {
        Switcher s;
        s.program = 0; s.preview = 1; s.type = Switcher::Type::Cut;
        QVERIFY(s.take());
        QCOMPARE(s.program, 1);
        QCOMPARE(s.preview, 0);
        QVERIFY(!s.running());
        QVERIFY(!s.cut() || s.program == 0);   // aperçu != programme : une coupure est possible
    }

    void switcherFadeRuns() {
        Switcher s;
        s.program = 0; s.preview = 2; s.type = Switcher::Type::Fade; s.durationMs = 60000;
        QVERIFY(s.take());
        QVERIFY(s.running());
        const auto st = s.update();
        QVERIFY(st.running);
        QCOMPARE(st.from, 0);
        QCOMPARE(st.to, 2);
        QVERIFY(!s.take());                    // pas de transition pendant une transition
        s.clamp(1);                            // scènes supprimées : indices ramenés dans la plage
        QCOMPARE(s.program, 0);
        QCOMPARE(s.preview, 0);
    }

    void blendKeepsSize() {
        QImage a(16, 9, QImage::Format_RGBA8888_Premultiplied), b(16, 9, QImage::Format_RGBA8888_Premultiplied);
        a.fill(Qt::red);
        b.fill(Qt::blue);
        for (auto type : Switcher::allTypes()) {
            const QImage out = Switcher::blend(type, a, b, 0.5f);
            QCOMPARE(out.size(), QSize(16, 9));
        }
    }

    void overlayJsonRoundTrip() {
        Overlay o;
        o.ltTitle = "Titre"; o.tickerText = "Flash"; o.showLive = true; o.tickerSpeed = 200;
        o.rundown.append(Overlay::RundownItem{QStringLiteral("Sujet 1"), QStringLiteral("Sous-titre")});
        o.ltVisible = true;
        Overlay r;
        r.fromJson(o.toJson());
        QCOMPARE(r.ltTitle, QString("Titre"));
        QCOMPARE(r.tickerSpeed, 200);
        QVERIFY(r.showLive);
        QCOMPARE(r.rundown.size(), 1);
        QVERIFY(!r.ltVisible);                 // l'antenne redémarre toujours sans bandeau affiché
    }

    void sharedSourceStaysSharedAfterReload() {
        Project p;
        auto src = Registry::instance().createSource("color", {}, "Partagée");
        p.currentScene()->add(std::make_shared<SceneItem>(src));
        auto b = std::make_shared<Scene>("B");
        b->add(std::make_shared<SceneItem>(src));
        p.scenes.append(b);

        Project q;
        QVERIFY(q.fromJson(p.toJson(nullptr), nullptr));
        QCOMPARE(q.scenes.size(), 2);
        // une seule instance (une caméra ne doit pas être ouverte deux fois)
        QCOMPARE(q.scenes[0]->items[0]->source().get(), q.scenes[1]->items[0]->source().get());
    }

    void streamKeyIsRedacted() {
        const QString target = "rtmp://live.example.com/app/SECRETKEY123";
        const QString msg = FfmpegOutput::redactTarget("Failed to open " + target + ": Connection refused", target);
        QVERIFY(!msg.contains("SECRETKEY123"));
        QVERIFY(msg.contains("live.example.com"));
    }

    void ffmpegArguments() {
        FfmpegOutput::Config c;
        c.target = "out.mkv";
        c.width = 1280; c.height = 720; c.fps = 60;
        const QStringList a = FfmpegOutput::buildArguments(c, 4242);
        QVERIFY(a.contains("tcp://127.0.0.1:4242"));
        QVERIFY(a.contains("1280x720"));
        QVERIFY(a.contains("libx264"));
        QCOMPARE(a.last(), QString("out.mkv"));
        QVERIFY(!a.contains("-thread_queue_size"));   // refusé par ffmpeg 8+ avant une entrée
    }
};

QTEST_MAIN(CoreTests)
#include "test_core.moc"
