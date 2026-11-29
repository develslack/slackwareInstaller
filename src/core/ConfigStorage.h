#pragma once

#include <QString>

struct InstallContext;

class ConfigStorage {
public:
    // Determina la ruta escribible óptima (USB stick si es escribible, o /run/slack-installer)
    static QString resolveConfigFilePath();

    // Guarda de forma atómica el estado acumulado hasta la etapa indicada
    static bool saveContext(InstallContext& context, int completedStep, QString* outError = nullptr);

    // Genera el contenido legible en formato KEY=VALUE para mostrarlo en el resumen
    static QString serializeToConf(const InstallContext& context, int completedStep);
};
