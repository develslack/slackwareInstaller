#pragma once

#include <QString>
#include <QWidget>

struct InstallContext;

class IInstallerModule {
public:
    virtual ~IInstallerModule() = default;

    virtual QString title() const = 0;
    virtual QWidget* widget() = 0;

    virtual void onEnter(InstallContext* context) { Q_UNUSED(context); }
    virtual bool validate(InstallContext* context, QString* errorMessage) = 0;
};
