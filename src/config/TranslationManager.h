#ifndef TRANSLATION_MANAGER_H
#define TRANSLATION_MANAGER_H

#include <QObject>
#include <QString>
#include <QMap>

namespace GnssAnalyzer::Config {

class TranslationManager : public QObject {
    Q_OBJECT
public:
    static TranslationManager& instance();

    void setLanguage(const QString& lang);
    QString currentLanguage() const;

    QString translate(const QString& key) const;

signals:
    void languageChanged(const QString& lang);

private:
    TranslationManager();
    ~TranslationManager() = default;
    TranslationManager(const TranslationManager&) = delete;
    TranslationManager& operator=(const TranslationManager&) = delete;

    void initTranslations();

    QString m_currentLang = "EN";
    QMap<QString, QMap<QString, QString>> m_translations; // lang -> (key -> value)
};

} // namespace GnssAnalyzer::Config

#endif // TRANSLATION_MANAGER_H
