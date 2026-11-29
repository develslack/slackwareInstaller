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

    // Indica en tiempo real si la etapa está lista para habilitar el botón "Siguiente"
    virtual bool isComplete() const = 0;

    virtual bool validate(InstallContext* context, QString* errorMessage) = 0;

    void setStateChangedCallback(std::function<void(bool)> callback) {
        m_stateCallback = std::move(callback);
    }

protected:
    void notifyStateChanged() {
        if (m_stateCallback) {
            m_stateCallback(isComplete());
        }
    }

private:
    std::function<void(bool)> m_stateCallback;

};
