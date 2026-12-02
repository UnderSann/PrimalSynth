#ifndef ACCOUNTDIALOG_H
#define ACCOUNTDIALOG_H

#include <QDialog>
#include <QStackedWidget>
#include <QTabWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QLabel>
#include <QListWidget>
#include <QMap>
#include <QByteArray>
#include "FirebaseManager.h"

class AccountDialog : public QDialog {
    Q_OBJECT

public:
    explicit AccountDialog(FirebaseManager* firebase,
                           const QString& localPresetsDir,
                           QWidget* parent = nullptr);

signals:
    void requestSaveCurrentPreset(const QString& presetName);
    void requestLoadPresetData(const QByteArray& rawData);

private slots:
    void onLoginClicked();
    void onRegisterClicked();
    void onLogoutClicked();

    void onAuthSuccess(const QString& email);
    void onAuthError(const QString& errorMessage);
    void onSignedOut();

    void onRefreshPresetsClicked();
    void onSaveToCloudClicked();
    void onLoadFromCloudClicked();
    void onDeleteFromCloudClicked();
    void onSyncClicked();

    void onPresetsLoaded(const QMap<QString, QByteArray>& presets);
    void onPresetSaved(const QString& presetName);
    void onPresetDeleted(const QString& presetName);
    void onCloudError(const QString& errorMessage);

private:
    void setupUI();
    void setBusy(bool busy);
    void setStatus(QLabel* label, const QString& text, bool isError = false);

    FirebaseManager* m_firebase;
    QString m_localPresetsDir;
    QMap<QString, QByteArray> m_cachedPresets;
    int m_pendingSyncUploads = 0;

    QStackedWidget* m_stack;

    // Вкладка входа
    QTabWidget* m_authTabs;
    QLineEdit* m_loginEmailEdit;
    QLineEdit* m_loginPassEdit;
    QCheckBox* m_loginShowPass;
    QPushButton* m_loginButton;

    // Вкладка регистрации
    QLineEdit* m_regEmailEdit;
    QLineEdit* m_regPassEdit;
    QLineEdit* m_regConfirmEdit;
    QCheckBox* m_regShowPass;
    QPushButton* m_registerButton;

    QLabel* m_authStatusLabel;

    // Страница облака и синхронизации
    QLabel* m_userEmailLabel;
    QPushButton* m_logoutButton;
    QListWidget* m_presetsList;
    QLineEdit* m_newPresetNameEdit;
    QPushButton* m_saveCloudButton;
    QPushButton* m_loadCloudButton;
    QPushButton* m_deleteCloudButton;
    QPushButton* m_refreshButton;
    QPushButton* m_syncButton;
    QLabel* m_cloudStatusLabel;
};

#endif // ACCOUNTDIALOG_H
