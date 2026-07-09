#ifndef ABOUT_TAB_H
#define ABOUT_TAB_H

#include <QWidget>

class QLabel;
class QGroupBox;
class QPushButton;

namespace GnssAnalyzer::Ui {

class AboutTab : public QWidget {
    Q_OBJECT
public:
    explicit AboutTab(QWidget* parent = nullptr);

    void retranslateUi();

private slots:
    void showUserGuide();

private:
    void setupUi();

    QGroupBox* m_aboutBox = nullptr;
    QLabel* m_titleLabel = nullptr;
    QLabel* m_descriptionTag = nullptr;
    QLabel* m_descriptionValue = nullptr;
    QLabel* m_authorTag = nullptr;
    QLabel* m_authorValue = nullptr;
    QLabel* m_emailTag = nullptr;
    QLabel* m_emailValue = nullptr;
    QLabel* m_versionTag = nullptr;
    QLabel* m_versionValue = nullptr;
    QLabel* m_timeTag = nullptr;
    QLabel* m_timeValue = nullptr;
    QLabel* m_copyrightTag = nullptr;
    QLabel* m_copyrightValue = nullptr;
    QPushButton* m_guideButton = nullptr;
};

} // namespace GnssAnalyzer::Ui

#endif // ABOUT_TAB_H
