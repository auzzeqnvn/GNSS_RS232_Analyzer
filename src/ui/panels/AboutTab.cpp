#include "ui/panels/AboutTab.h"
#include "config/TranslationManager.h"
#include <QDateTime>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>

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

    layout->addWidget(m_titleLabel);
    layout->addWidget(m_aboutBox);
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
}

} // namespace GnssAnalyzer::Ui
