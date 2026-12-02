#include "FirebaseManager.h"
#include "FirebaseConfig.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QUrl>
#include <QRegularExpression>

FirebaseManager::FirebaseManager(QObject* parent)
    : QObject(parent)
    , m_network(new QNetworkAccessManager(this))
    , m_apiKey(FirebaseConfig::API_KEY)
    , m_dbUrl(FirebaseConfig::DB_URL)
{
}

void FirebaseManager::signUp(const QString& email, const QString& password) {
    sendAuthRequest("accounts:signUp", email, password);
}

void FirebaseManager::signIn(const QString& email, const QString& password) {
    sendAuthRequest("accounts:signInWithPassword", email, password);
}

void FirebaseManager::signOut() {
    m_idToken.clear();
    m_uid.clear();
    m_email.clear();
    emit signedOut();
}

void FirebaseManager::deleteAccount() {
    if (!isLoggedIn()) {
        emit authError("Сначала войдите в аккаунт.");
        return;
    }

    // 1. Сначала удаляем все данные пользователя из Realtime Database
    QUrl dbUrl(QString("%1/users/%2.json?auth=%3")
                   .arg(m_dbUrl, m_uid, m_idToken));

    QNetworkRequest dbRequest(dbUrl);
    QNetworkReply* dbReply = m_network->deleteResource(dbRequest);

    connect(dbReply, &QNetworkReply::finished, this, [this, dbReply]() {
        dbReply->deleteLater();
        // 2. Затем удаляем сам аккаунт в Firebase Auth
        sendDeleteAuthAccount();
    });
}

void FirebaseManager::sendDeleteAuthAccount() {
    QUrl url(QString("https://identitytoolkit.googleapis.com/v1/accounts:delete?key=%1")
                 .arg(m_apiKey));

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QJsonObject payload;
    payload["idToken"] = m_idToken;

    QNetworkReply* reply = m_network->post(request, QJsonDocument(payload).toJson());

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QByteArray data = reply->readAll();
        bool hasError = (reply->error() != QNetworkReply::NoError);
        QString networkErr = reply->errorString();
        reply->deleteLater();

        if (hasError) {
            emit authError(parseFirebaseError(data, networkErr));
            return;
        }

        m_idToken.clear();
        m_uid.clear();
        m_email.clear();
        emit accountDeleted();
        emit signedOut();
    });
}

void FirebaseManager::sendAuthRequest(const QString& endpoint, const QString& email, const QString& password) {
    QUrl url(QString("https://identitytoolkit.googleapis.com/v1/%1?key=%2")
                 .arg(endpoint, m_apiKey));

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QJsonObject payload;
    payload["email"] = email.trimmed();
    payload["password"] = password;
    payload["returnSecureToken"] = true;

    QNetworkReply* reply = m_network->post(request, QJsonDocument(payload).toJson());

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QByteArray data = reply->readAll();
        bool hasError = (reply->error() != QNetworkReply::NoError);
        QString networkErr = reply->errorString();
        reply->deleteLater();

        if (hasError) {
            emit authError(parseFirebaseError(data, networkErr));
            return;
        }

        QJsonDocument doc = QJsonDocument::fromJson(data);
        QJsonObject obj = doc.object();

        m_idToken = obj["idToken"].toString();
        m_uid = obj["localId"].toString();
        m_email = obj["email"].toString();

        if (m_idToken.isEmpty() || m_uid.isEmpty()) {
            emit authError("Некорректный ответ сервера авторизации.");
            return;
        }

        emit authSuccess(m_email);
    });
}

void FirebaseManager::savePreset(const QString& presetName, const QByteArray& rawData) {
    if (!isLoggedIn()) {
        emit cloudError("Сначала войдите в аккаунт.");
        return;
    }

    QString safeName = sanitizeKey(presetName);
    if (safeName.isEmpty()) {
        emit cloudError("Недопустимое имя пресета.");
        return;
    }

    QUrl url(QString("%1/users/%2/presets/%3.json?auth=%4")
                 .arg(m_dbUrl, m_uid, safeName, m_idToken));

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QJsonObject payload;
    payload["data"] = QString::fromLatin1(rawData.toBase64());

    QNetworkReply* reply = m_network->put(request, QJsonDocument(payload).toJson());

    connect(reply, &QNetworkReply::finished, this, [this, reply, safeName]() {
        QByteArray data = reply->readAll();
        bool hasError = (reply->error() != QNetworkReply::NoError);
        QString networkErr = reply->errorString();
        reply->deleteLater();

        if (hasError) {
            emit cloudError(parseFirebaseError(data, networkErr));
            return;
        }

        emit presetSaved(safeName);
    });
}

void FirebaseManager::fetchPresets() {
    if (!isLoggedIn()) {
        emit cloudError("Сначала войдите в аккаунт.");
        return;
    }

    QUrl url(QString("%1/users/%2/presets.json?auth=%3")
                 .arg(m_dbUrl, m_uid, m_idToken));

    QNetworkRequest request(url);
    QNetworkReply* reply = m_network->get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QByteArray data = reply->readAll();
        bool hasError = (reply->error() != QNetworkReply::NoError);
        QString networkErr = reply->errorString();
        reply->deleteLater();

        if (hasError) {
            emit cloudError(parseFirebaseError(data, networkErr));
            return;
        }

        QMap<QString, QByteArray> result;
        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (doc.isObject()) {
            QJsonObject root = doc.object();
            for (auto it = root.begin(); it != root.end(); ++it) {
                if (it.value().isObject()) {
                    QString base64Str = it.value().toObject()["data"].toString();
                    if (!base64Str.isEmpty()) {
                        result.insert(it.key(), QByteArray::fromBase64(base64Str.toLatin1()));
                    }
                }
            }
        }

        emit presetsLoaded(result);
    });
}

void FirebaseManager::deletePreset(const QString& presetName) {
    if (!isLoggedIn()) {
        emit cloudError("Сначала войдите в аккаунт.");
        return;
    }

    QString safeName = sanitizeKey(presetName);
    QUrl url(QString("%1/users/%2/presets/%3.json?auth=%4")
                 .arg(m_dbUrl, m_uid, safeName, m_idToken));

    QNetworkRequest request(url);
    QNetworkReply* reply = m_network->deleteResource(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply, safeName]() {
        QByteArray data = reply->readAll();
        bool hasError = (reply->error() != QNetworkReply::NoError);
        QString networkErr = reply->errorString();
        reply->deleteLater();

        if (hasError) {
            emit cloudError(parseFirebaseError(data, networkErr));
            return;
        }

        emit presetDeleted(safeName);
    });
}

QString FirebaseManager::sanitizeKey(const QString& name) const {
    QString clean = name.trimmed();
    clean.replace(QRegularExpression("[\\.\\$\\#\\[\\]/]"), "_");
    return clean;
}

QString FirebaseManager::parseFirebaseError(const QByteArray& responseData, const QString& fallback) const {
    QJsonDocument doc = QJsonDocument::fromJson(responseData);
    if (doc.isObject()) {
        QJsonObject root = doc.object();
        if (root.contains("error")) {
            QString rawCode;
            if (root["error"].isObject()) {
                rawCode = root["error"].toObject()["message"].toString();
            } else if (root["error"].isString()) {
                rawCode = root["error"].toString();
            }
            if (!rawCode.isEmpty()) {
                return translateErrorCode(rawCode);
            }
        }
    }
    return fallback;
}

QString FirebaseManager::translateErrorCode(const QString& code) const {
    if (code.contains("EMAIL_EXISTS")) return "Аккаунт с таким email уже существует.";
    if (code.contains("INVALID_EMAIL")) return "Некорректный формат email.";
    if (code.contains("WEAK_PASSWORD")) return "Слишком слабый пароль (минимум 6 символов).";
    if (code.contains("EMAIL_NOT_FOUND")) return "Пользователь с таким email не найден.";
    if (code.contains("INVALID_PASSWORD") || code.contains("INVALID_LOGIN_CREDENTIALS"))
        return "Неверный email или пароль.";
    if (code.contains("USER_DISABLED")) return "Этот аккаунт заблокирован.";
    if (code.contains("TOO_MANY_ATTEMPTS_TRY_LATER"))
        return "Слишком много попыток. Попробуйте позже.";
    if (code.contains("CREDENTIAL_TOO_OLD_LOGIN_AGAIN"))
        return "Для удаления аккаунта нужно выйти и войти в него заново.";
    if (code.contains("Permission denied"))
        return "Нет доступа к базе данных (проверьте Rules в Firebase Console).";
    return code;
}
