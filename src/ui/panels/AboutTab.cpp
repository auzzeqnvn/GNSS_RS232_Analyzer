#include "ui/panels/AboutTab.h"
// Force rebuild for version 1.2.0 time update - 2026-07-16 09:02:07
#include "config/TranslationManager.h"
#include <QDateTime>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>
#include <QPushButton>
#include <QDialog>
#include <QTextBrowser>
#include <QFile>
#include <QCoreApplication>
#include <QDir>

namespace GnssAnalyzer::Ui {

AboutTab::AboutTab(QWidget* parent) : QWidget(parent) {
    setupUi();
    retranslateUi();
}

void AboutTab::setupUi() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    m_aboutBox = new QGroupBox(this);
    auto* formLayout = new QFormLayout(m_aboutBox);
    formLayout->setSpacing(10);

    m_titleLabel = new QLabel(this);
    m_titleLabel->setWordWrap(true);
    m_titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #60A5FA;");

    m_descriptionTag = new QLabel(this);
    m_descriptionValue = new QLabel(this);
    m_descriptionValue->setWordWrap(true);

    m_authorTag = new QLabel(this);
    m_authorValue = new QLabel(this);

    m_emailTag = new QLabel(this);
    m_emailValue = new QLabel(this);
    m_emailValue->setTextInteractionFlags(Qt::TextSelectableByMouse);

    m_versionTag = new QLabel(this);
    m_versionValue = new QLabel(this);

    m_timeTag = new QLabel(this);
    m_timeValue = new QLabel(this);

    m_copyrightTag = new QLabel(this);
    m_copyrightValue = new QLabel(this);
    m_copyrightValue->setWordWrap(true);

    formLayout->addRow(m_descriptionTag, m_descriptionValue);
    formLayout->addRow(m_authorTag, m_authorValue);
    formLayout->addRow(m_emailTag, m_emailValue);
    formLayout->addRow(m_versionTag, m_versionValue);
    formLayout->addRow(m_timeTag, m_timeValue);
    formLayout->addRow(m_copyrightTag, m_copyrightValue);

    m_guideButton = new QPushButton(this);
    m_guideButton->setStyleSheet("background-color: #2563EB; color: white; padding: 8px 16px; font-weight: bold; border-radius: 4px; border: none;");
    connect(m_guideButton, &QPushButton::clicked, this, &AboutTab::showUserGuide);

    layout->addWidget(m_titleLabel);
    layout->addWidget(m_aboutBox);
    layout->addWidget(m_guideButton);
    layout->addStretch();
}

void AboutTab::retranslateUi() {
    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();

    m_aboutBox->setTitle(tm.translate("about_group_title"));
    m_titleLabel->setText(tm.translate("about_title"));
    m_descriptionTag->setText(tm.translate("about_description_label"));
    m_descriptionValue->setText(tm.translate("about_description_value"));
    m_authorTag->setText(tm.translate("about_author_label"));
    m_authorValue->setText(tm.translate("about_author_value"));
    m_emailTag->setText(tm.translate("about_email_label"));
    m_emailValue->setText(tm.translate("about_email_value"));
    m_versionTag->setText(tm.translate("about_version_label"));
    m_versionValue->setText(tm.translate("about_version_value"));
    m_timeTag->setText(tm.translate("about_time_label"));
    m_timeValue->setText(QString("%1 %2").arg(QString::fromLatin1(__DATE__), QString::fromLatin1(__TIME__)));
    m_copyrightTag->setText(tm.translate("about_copyright_label"));
    m_copyrightValue->setText(tm.translate("about_copyright_value"));
    m_guideButton->setText(tm.translate("btn_user_guide"));
}

void AboutTab::showUserGuide() {
    using Config::TranslationManager;
    const auto& tm = TranslationManager::instance();
    QString lang = tm.currentLanguage().toLower();

    QString fileName = QString("user_guide_%1.txt").arg(lang);
    QString filePath = QDir(QCoreApplication::applicationDirPath()).filePath(fileName);

    QFile file(filePath);
    QString content;
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        content = QString::fromUtf8(file.readAll());
        file.close();
    } else {
        content = tm.translate("guide_file_missing").arg(fileName);
    }

    auto* dialog = new QDialog(this);
    dialog->setWindowTitle(tm.translate("btn_user_guide"));
    dialog->resize(650, 450);

    auto* dialogLayout = new QVBoxLayout(dialog);
    dialogLayout->setContentsMargins(12, 12, 12, 12);
    dialogLayout->setSpacing(10);

    auto* textBrowser = new QTextBrowser(dialog);
    textBrowser->setStyleSheet(
        "QTextBrowser { background-color: #101524; color: #F3F4F6; border: 1px solid #26354D; padding: 12px; font-family: 'Segoe UI', Arial; font-size: 13px; line-height: 1.4; }"
    );

    if (content.trimmed().startsWith("#")) {
        textBrowser->setMarkdown(content);
    } else {
        textBrowser->setPlainText(content);
    }

    auto* closeButton = new QPushButton(tm.translate("btn_close"), dialog);
    closeButton->setStyleSheet("background-color: #1F2937; border: 1px solid #26354D; color: #F3F4F6; padding: 6px 14px; border-radius: 4px; font-weight: bold; align-self: right;");
    connect(closeButton, &QPushButton::clicked, dialog, &QDialog::accept);

    dialogLayout->addWidget(textBrowser);
    dialogLayout->addWidget(closeButton);

    dialog->exec();
}

} // namespace GnssAnalyzer::Ui
