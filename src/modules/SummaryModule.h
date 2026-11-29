#pragma once

#include <QWidget>
#include "IInstallerModule.h"

class QLabel;
class QPlainTextEdit;

class SummaryModule : public QWidget, public IInstallerModule {
    Q_OBJECT

public:
    explicit SummaryModule(QWidget* parent = nullptr);

    QString title() const override { return QStringLiteral("Resumen y Confirmación"); }
    QWidget* widget() override { return this; }

    void onEnter(InstallContext* context) override;
    bool isComplete() const override;
    bool validate(InstallContext* context, QString* errorMessage) override;

private:
    void setupUi();
    bool confirmAllSettings();
    bool confirmDiskDestruction();

    bool m_allStepsVerified = false;
    QLabel* m_configPathLabel = nullptr;
    QLabel* m_summaryHtmlLabel = nullptr;
    QPlainTextEdit* m_rawConfPreview = nullptr;
};
