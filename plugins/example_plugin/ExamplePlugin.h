#pragma once
#include "plugin/PluginInterface.h"
#include <QObject>

/// Plugin d'exemple : ajoute une source "Horloge", un filtre "Inversion des couleurs"
/// et une entrée de menu.
class ExamplePlugin : public QObject, public promedia::IProMediaPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID PROMEDIA_PLUGIN_IID FILE "plugin.json")
    Q_INTERFACES(promedia::IProMediaPlugin)
public:
    QString pluginId() const override { return "org.promediastudio.example"; }
    QString pluginName() const override { return tr("Plugin d'exemple (Horloge, Inversion)"); }
    QString pluginVersion() const override { return "1.0.0"; }
    void registerTypes(promedia::Registry& registry) override;
    void initialize(promedia::PluginHost* host) override;
};
