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
#include <QIcon>
#include <QMap>
#include <QByteArray>
#include <QKeyEvent>
#include <QEvent>
#include "FirebaseManager.h"

class AccountDialog : public QDialog {
    Q_OBJECT

public:
    explicit AccountDialog(FirebaseManager* firebase,
                           const QString& localPresetsDir,
                           const QString& currentPresetName,
                           int initialTab = 0,
                           bool focusSaveField = false,
                           QWidget* parent = nullptr);

    void openMode(const QString& currentPresetName, int initialTab, bool focusSaveField);
    void notifyLocalPresetSaved(const QString& presetName);

signals:
    void requestSaveCurrentPreset(const QString& presetName);
    void requestLoadPresetData(const QString& presetName, const QByteArray& rawData);
    void forwardKeyPress(int scancode);
    void forwardKeyRelease(int scancode);

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private slots:
    void onLoginClicked();
    void onRegisterClicked();
    void onLogoutClicked();
    void onDeleteAccountClicked();

    void onAuthSuccess(const QString& email);
    void onAuthError(const QString& errorMessage);
    void onSignedOut();
    void onAccountDeleted();

    void onRefreshPresetsClicked();
    void onSavePresetClicked();
    void onLoadPresetClicked();
    void onDeletePresetClicked();
    void onSyncClicked();

    void onPresetsLoaded(const QMap<QString, QByteArray>& presets);
    void onPresetSaved(const QString& presetName);
    void onPresetDeleted(const QString& presetName);
    void onCloudError(const QString& errorMessage);

private:
    void setupUI();
    void setBusy(bool busy);
    void setStatus(QLabel* label, const QString& text, bool isError = false);
    void loadLocalPresets();
    void rebuildPresetsList();
    void updateCloudControlsState();
    QIcon createCloudIcon(bool synced) const;

    FirebaseManager* m_firebase;
    QString m_localPresetsDir;
    QMap<QString, QByteArray> m_localPresets;
    QMap<QString, QByteArray> m_cloudPresets;
    int m_pendingSyncUploads = 0;

    QIcon m_cloudSyncedIcon;
    QIcon m_cloudOfflineIcon;

    QTabWidget* m_mainTabs;

    // Вкладка 0: Пресеты (локальные + облачные)
    QLineEdit* m_presetNameEdit;
    QPushButton* m_saveButton;
    QListWidget* m_presetsList;
    QPushButton* m_loadButton;
    QPushButton* m_deleteButton;
    QPushButton* m_refreshButton;
    QPushButton* m_syncButton;
    QLabel* m_presetsStatusLabel;

    // Вкладка 1: Аккаунт
    QStackedWidget* m_accountStack;
    QTabWidget* m_authTabs;

    QLineEdit* m_loginEmailEdit;
    QLineEdit* m_loginPassEdit;
    QCheckBox* m_loginShowPass;
    QPushButton* m_loginButton;

    QLineEdit* m_regEmailEdit;
    QLineEdit* m_regPassEdit;
    QLineEdit* m_regConfirmEdit;
    QCheckBox* m_regShowPass;
    QPushButton* m_registerButton;

    QLabel* m_authStatusLabel;

    QLabel* m_userEmailLabel;
    QPushButton* m_logoutButton;
    QPushButton* m_deleteAccountButton;
    QLabel* m_profileStatusLabel;
};

#endif // ACCOUNTDIALOG_H
