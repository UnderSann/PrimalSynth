#include "AccountDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>

AccountDialog::AccountDialog(FirebaseManager* firebase,
                             const QString& localPresetsDir,
                             QWidget* parent)
    : QDialog(parent)
    , m_firebase(firebase)
    , m_localPresetsDir(localPresetsDir)
{
    setWindowTitle("Аккаунт и облачные пресеты");
    setMinimumSize(440, 420);
    setupUI();

    QSettings settings("PrimalSynth", "SynthDemo");
    QString lastEmail = settings.value("account/lastEmail").toString();
    m_loginEmailEdit->setText(lastEmail);

    connect(m_firebase, &FirebaseManager::authSuccess, this, &AccountDialog::onAuthSuccess);
    connect(m_firebase, &FirebaseManager::authError, this, &AccountDialog::onAuthError);
    connect(m_firebase, &FirebaseManager::signedOut, this, &AccountDialog::onSignedOut);

    connect(m_firebase, &FirebaseManager::presetsLoaded, this, &AccountDialog::onPresetsLoaded);
    connect(m_firebase, &FirebaseManager::presetSaved, this, &AccountDialog::onPresetSaved);
    connect(m_firebase, &FirebaseManager::presetDeleted, this, &AccountDialog::onPresetDeleted);
    connect(m_firebase, &FirebaseManager::cloudError, this, &AccountDialog::onCloudError);

    if (m_firebase->isLoggedIn()) {
        m_userEmailLabel->setText("Пользователь: " + m_firebase->userEmail());
        m_stack->setCurrentIndex(1);
        setStatus(m_cloudStatusLabel, "Загрузка облачных пресетов...");
        m_firebase->fetchPresets();
    } else {
        m_stack->setCurrentIndex(0);
    }
}

void AccountDialog::setupUI() {
    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    m_stack = new QStackedWidget(this);
    rootLayout->addWidget(m_stack);

    // =====================================================
    // Страница 0: Авторизация и регистрация
    // =====================================================
    QWidget* authPage = new QWidget(this);
    QVBoxLayout* authLayout = new QVBoxLayout(authPage);
    authLayout->setContentsMargins(0, 0, 0, 0);

    m_authTabs = new QTabWidget(authPage);

    // --- Вкладка "Вход" ---
    QWidget* loginTab = new QWidget(authPage);
    QVBoxLayout* loginLayout = new QVBoxLayout(loginTab);

    QFormLayout* loginForm = new QFormLayout();
    m_loginEmailEdit = new QLineEdit(loginTab);
    m_loginEmailEdit->setPlaceholderText("example@mail.com");
    m_loginPassEdit = new QLineEdit(loginTab);
    m_loginPassEdit->setEchoMode(QLineEdit::Password);
    m_loginPassEdit->setPlaceholderText("Введите пароль");

    loginForm->addRow("Email:", m_loginEmailEdit);
    loginForm->addRow("Пароль:", m_loginPassEdit);
    loginLayout->addLayout(loginForm);

    m_loginShowPass = new QCheckBox("Показать пароль", loginTab);
    connect(m_loginShowPass, &QCheckBox::toggled, this, [this](bool checked) {
        m_loginPassEdit->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
    });
    loginLayout->addWidget(m_loginShowPass);

    m_loginButton = new QPushButton("Войти", loginTab);
    connect(m_loginButton, &QPushButton::clicked, this, &AccountDialog::onLoginClicked);
    connect(m_loginPassEdit, &QLineEdit::returnPressed, this, &AccountDialog::onLoginClicked);
    loginLayout->addWidget(m_loginButton);
    loginLayout->addStretch();

    m_authTabs->addTab(loginTab, "Вход");

    // --- Вкладка "Регистрация" ---
    QWidget* regTab = new QWidget(authPage);
    QVBoxLayout* regLayout = new QVBoxLayout(regTab);

    QFormLayout* regForm = new QFormLayout();
    m_regEmailEdit = new QLineEdit(regTab);
    m_regEmailEdit->setPlaceholderText("example@mail.com");
    m_regPassEdit = new QLineEdit(regTab);
    m_regPassEdit->setEchoMode(QLineEdit::Password);
    m_regPassEdit->setPlaceholderText("Минимум 6 символов");
    m_regConfirmEdit = new QLineEdit(regTab);
    m_regConfirmEdit->setEchoMode(QLineEdit::Password);
    m_regConfirmEdit->setPlaceholderText("Повторите пароль");

    regForm->addRow("Email:", m_regEmailEdit);
    regForm->addRow("Пароль:", m_regPassEdit);
    regForm->addRow("Повтор:", m_regConfirmEdit);
    regLayout->addLayout(regForm);

    m_regShowPass = new QCheckBox("Показать пароль", regTab);
    connect(m_regShowPass, &QCheckBox::toggled, this, [this](bool checked) {
        QLineEdit::EchoMode mode = checked ? QLineEdit::Normal : QLineEdit::Password;
        m_regPassEdit->setEchoMode(mode);
        m_regConfirmEdit->setEchoMode(mode);
    });
    regLayout->addWidget(m_regShowPass);

    m_registerButton = new QPushButton("Создать аккаунт", regTab);
    connect(m_registerButton, &QPushButton::clicked, this, &AccountDialog::onRegisterClicked);
    connect(m_regConfirmEdit, &QLineEdit::returnPressed, this, &AccountDialog::onRegisterClicked);
    regLayout->addWidget(m_registerButton);
    regLayout->addStretch();

    m_authTabs->addTab(regTab, "Регистрация");

    authLayout->addWidget(m_authTabs);

    m_authStatusLabel = new QLabel("", authPage);
    m_authStatusLabel->setWordWrap(true);
    authLayout->addWidget(m_authStatusLabel);

    m_stack->addWidget(authPage);

    // =====================================================
    // Страница 1: Облачные пресеты и синхронизация
    // =====================================================
    QWidget* profilePage = new QWidget(this);
    QVBoxLayout* profileLayout = new QVBoxLayout(profilePage);
    profileLayout->setContentsMargins(0, 0, 0, 0);

    // Группа профиля
    QGroupBox* profileGroup = new QGroupBox("Профиль", profilePage);
    QHBoxLayout* headerLayout = new QHBoxLayout(profileGroup);

    m_userEmailLabel = new QLabel("", profileGroup);
    m_logoutButton = new QPushButton("Выйти", profileGroup);
    headerLayout->addWidget(m_userEmailLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(m_logoutButton);
    profileLayout->addWidget(profileGroup);

    // Группа облачных пресетов
    QGroupBox* presetsGroup = new QGroupBox("Облачные пресеты", profilePage);
    QVBoxLayout* presetsLayout = new QVBoxLayout(presetsGroup);

    QHBoxLayout* saveRow = new QHBoxLayout();
    m_newPresetNameEdit = new QLineEdit(presetsGroup);
    m_newPresetNameEdit->setPlaceholderText("Имя пресета...");
    m_saveCloudButton = new QPushButton("Сохранить текущий", presetsGroup);
    saveRow->addWidget(m_newPresetNameEdit);
    saveRow->addWidget(m_saveCloudButton);
    presetsLayout->addLayout(saveRow);

    m_presetsList = new QListWidget(presetsGroup);
    presetsLayout->addWidget(m_presetsList);

    QHBoxLayout* actionsRow = new QHBoxLayout();
    m_loadCloudButton = new QPushButton("Загрузить в синт", presetsGroup);
    m_deleteCloudButton = new QPushButton("Удалить", presetsGroup);
    m_refreshButton = new QPushButton("Обновить", presetsGroup);
    actionsRow->addWidget(m_loadCloudButton);
    actionsRow->addWidget(m_deleteCloudButton);
    actionsRow->addWidget(m_refreshButton);
    presetsLayout->addLayout(actionsRow);

    m_syncButton = new QPushButton("Синхронизировать с папкой SynthPresets (ПК ↔ Облако)", presetsGroup);
    presetsLayout->addWidget(m_syncButton);

    profileLayout->addWidget(presetsGroup, 1);

    m_cloudStatusLabel = new QLabel("", profilePage);
    m_cloudStatusLabel->setWordWrap(true);
    profileLayout->addWidget(m_cloudStatusLabel);

    connect(m_logoutButton, &QPushButton::clicked, this, &AccountDialog::onLogoutClicked);
    connect(m_saveCloudButton, &QPushButton::clicked, this, &AccountDialog::onSaveToCloudClicked);
    connect(m_newPresetNameEdit, &QLineEdit::returnPressed, this, &AccountDialog::onSaveToCloudClicked);
    connect(m_loadCloudButton, &QPushButton::clicked, this, &AccountDialog::onLoadFromCloudClicked);
    connect(m_presetsList, &QListWidget::itemDoubleClicked, this, &AccountDialog::onLoadFromCloudClicked);
    connect(m_deleteCloudButton, &QPushButton::clicked, this, &AccountDialog::onDeleteFromCloudClicked);
    connect(m_refreshButton, &QPushButton::clicked, this, &AccountDialog::onRefreshPresetsClicked);
    connect(m_syncButton, &QPushButton::clicked, this, &AccountDialog::onSyncClicked);

    m_stack->addWidget(profilePage);
}

void AccountDialog::setBusy(bool busy) {
    m_loginButton->setEnabled(!busy);
    m_registerButton->setEnabled(!busy);
    m_saveCloudButton->setEnabled(!busy);
    m_loadCloudButton->setEnabled(!busy);
    m_deleteCloudButton->setEnabled(!busy);
    m_refreshButton->setEnabled(!busy);
    m_syncButton->setEnabled(!busy);
}

void AccountDialog::setStatus(QLabel* label, const QString& text, bool isError) {
    label->setStyleSheet(isError ? "color: #b00020;" : "color: gray; font-style: italic;");
    label->setText(text);
}

void AccountDialog::onLoginClicked() {
    QString email = m_loginEmailEdit->text().trimmed();
    QString pass = m_loginPassEdit->text();
    if (email.isEmpty() || pass.isEmpty()) {
        setStatus(m_authStatusLabel, "Введите email и пароль.", true);
        return;
    }
    setBusy(true);
    setStatus(m_authStatusLabel, "Выполняется вход...");
    m_firebase->signIn(email, pass);
}

void AccountDialog::onRegisterClicked() {
    QString email = m_regEmailEdit->text().trimmed();
    QString pass = m_regPassEdit->text();
    QString confirm = m_regConfirmEdit->text();

    if (email.isEmpty()) {
        setStatus(m_authStatusLabel, "Введите email.", true);
        return;
    }
    if (pass.length() < 6) {
        setStatus(m_authStatusLabel, "Пароль должен содержать минимум 6 символов.", true);
        return;
    }
    if (pass != confirm) {
        setStatus(m_authStatusLabel, "Пароли не совпадают.", true);
        return;
    }

    setBusy(true);
    setStatus(m_authStatusLabel, "Регистрация аккаунта...");
    m_firebase->signUp(email, pass);
}

void AccountDialog::onLogoutClicked() {
    m_firebase->signOut();
}

void AccountDialog::onAuthSuccess(const QString& email) {
    QSettings settings("PrimalSynth", "SynthDemo");
    settings.setValue("account/lastEmail", email);

    setBusy(false);
    m_authStatusLabel->clear();
    m_loginPassEdit->clear();
    m_regPassEdit->clear();
    m_regConfirmEdit->clear();

    m_userEmailLabel->setText("Пользователь: " + email);
    m_stack->setCurrentIndex(1);
    setStatus(m_cloudStatusLabel, "Вход выполнен. Загрузка пресетов...");
    m_firebase->fetchPresets();
}

void AccountDialog::onAuthError(const QString& errorMessage) {
    setBusy(false);
    setStatus(m_authStatusLabel, errorMessage, true);
}

void AccountDialog::onSignedOut() {
    m_cachedPresets.clear();
    m_presetsList->clear();
    m_stack->setCurrentIndex(0);
    setStatus(m_authStatusLabel, "Вы вышли из аккаунта.");
}

void AccountDialog::onRefreshPresetsClicked() {
    setBusy(true);
    setStatus(m_cloudStatusLabel, "Обновление списка...");
    m_firebase->fetchPresets();
}

void AccountDialog::onSaveToCloudClicked() {
    QString name = m_newPresetNameEdit->text().trimmed();
    if (name.isEmpty()) {
        setStatus(m_cloudStatusLabel, "Введите имя пресета.", true);
        return;
    }
    setBusy(true);
    setStatus(m_cloudStatusLabel, "Сохранение в облако...");
    emit requestSaveCurrentPreset(name);
}

void AccountDialog::onLoadFromCloudClicked() {
    QListWidgetItem* item = m_presetsList->currentItem();
    if (!item) {
        setStatus(m_cloudStatusLabel, "Выберите пресет из списка.", true);
        return;
    }
    QString name = item->text();
    if (m_cachedPresets.contains(name)) {
        emit requestLoadPresetData(m_cachedPresets.value(name));
        setStatus(m_cloudStatusLabel, "Пресет применён: " + name);
    }
}

void AccountDialog::onDeleteFromCloudClicked() {
    QListWidgetItem* item = m_presetsList->currentItem();
    if (!item) {
        setStatus(m_cloudStatusLabel, "Выберите пресет для удаления.", true);
        return;
    }
    setBusy(true);
    setStatus(m_cloudStatusLabel, "Удаление...");
    m_firebase->deletePreset(item->text());
}

void AccountDialog::onSyncClicked() {
    QDir dir(m_localPresetsDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    int downloaded = 0;
    int uploaded = 0;

    // 1. Скачиваем из облака те пресеты, которых нет локально
    for (auto it = m_cachedPresets.begin(); it != m_cachedPresets.end(); ++it) {
        QString filePath = dir.filePath(it.key() + ".synth");
        if (!QFile::exists(filePath)) {
            QFile file(filePath);
            if (file.open(QIODevice::WriteOnly)) {
                file.write(it.value());
                file.close();
                downloaded++;
            }
        }
    }

    // 2. Отправляем в облако локальные .synth файлы, которых ещё нет в облаке
    QStringList localFiles = dir.entryList({"*.synth"}, QDir::Files);
    m_pendingSyncUploads = 0;

    for (const QString& fileName : localFiles) {
        QString baseName = QFileInfo(fileName).completeBaseName();
        if (!m_cachedPresets.contains(baseName)) {
            QFile file(dir.filePath(fileName));
            if (file.open(QIODevice::ReadOnly)) {
                QByteArray raw = file.readAll();
                file.close();
                if (!raw.isEmpty()) {
                    m_pendingSyncUploads++;
                    uploaded++;
                    m_firebase->savePreset(baseName, raw);
                }
            }
        }
    }

    if (m_pendingSyncUploads > 0) {
        setBusy(true);
        setStatus(m_cloudStatusLabel,
                  QString("Синхронизация: скачано %1, отправляется %2...").arg(downloaded).arg(uploaded));
    } else if (downloaded > 0) {
        setStatus(m_cloudStatusLabel,
                  QString("Синхронизация завершена: скачано %1 пресет(ов) в SynthPresets.").arg(downloaded));
    } else {
        setStatus(m_cloudStatusLabel, "Всё уже синхронизировано.");
    }
}

void AccountDialog::onPresetsLoaded(const QMap<QString, QByteArray>& presets) {
    setBusy(false);
    m_cachedPresets = presets;
    m_presetsList->clear();
    for (auto it = presets.begin(); it != presets.end(); ++it) {
        m_presetsList->addItem(it.key());
    }
    setStatus(m_cloudStatusLabel, QString("Пресеты в облаке: %1").arg(presets.size()));
}

void AccountDialog::onPresetSaved(const QString& presetName) {
    if (m_pendingSyncUploads > 0) {
        m_pendingSyncUploads--;
        if (m_pendingSyncUploads == 0) {
            setStatus(m_cloudStatusLabel, "Синхронизация завершена!");
            m_firebase->fetchPresets();
        }
        return;
    }

    setBusy(false);
    m_newPresetNameEdit->clear();
    setStatus(m_cloudStatusLabel, "Сохранено в облако: " + presetName);
    m_firebase->fetchPresets();
}

void AccountDialog::onPresetDeleted(const QString& presetName) {
    setBusy(false);
    setStatus(m_cloudStatusLabel, "Удалено: " + presetName);
    m_firebase->fetchPresets();
}

void AccountDialog::onCloudError(const QString& errorMessage) {
    m_pendingSyncUploads = 0;
    setBusy(false);
    setStatus(m_cloudStatusLabel, "Ошибка облака: " + errorMessage, true);
}
