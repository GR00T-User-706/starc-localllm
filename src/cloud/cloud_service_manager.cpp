#include "cloud_service_manager.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcessEnvironment>
#include <QSharedPointer>
#include <QStringList>
#include <QTimer>

#include <limits>
#include <QUrl>

namespace ManagementLayer {
namespace {

const char* kBackendEnv = "STARC_LOCAL_LLM_BACKEND";
const char* kUrlEnv = "STARC_LOCAL_LLM_URL";
const char* kModelEnv = "STARC_LOCAL_LLM_MODEL";
const char* kDefaultBackend = "ollama";
const char* kDefaultModel = "llama3.1";
const char* kDefaultOllamaUrl = "http://127.0.0.1:11434/api/generate";
const char* kDefaultOpenAiUrl = "http://127.0.0.1:8000/v1/chat/completions";

QString envValue(const char* _key, const QString& _fallback)
{
    const auto environment = QProcessEnvironment::systemEnvironment();
    const auto value = environment.value(QString::fromLatin1(_key)).trimmed();
    return value.isEmpty() ? _fallback : value;
}

QString joinedPrompt(const QString& _prefix, const QString& _prompt, const QString& _suffix)
{
    QStringList parts;
    for (const auto& part : { _prefix, _prompt, _suffix }) {
        if (!part.trimmed().isEmpty()) {
            parts.append(part.trimmed());
        }
    }
    return parts.join("\n\n");
}

} // namespace

CloudServiceManager::CloudServiceManager(QObject* _parent)
    : QObject(_parent)
    , m_network(new QNetworkAccessManager(this))
{
}

CloudServiceManager::~CloudServiceManager() = default;

QVector<Domain::DocumentObjectType> CloudServiceManager::blockedDocumentTypes() const
{
    return {};
}

void CloudServiceManager::start()
{
    emit connected();
}

void CloudServiceManager::askConfirmationCode(const QString& _email)
{
    Q_UNUSED(_email)
    emit confirmationCodeInfoRecieved(6);
}

void CloudServiceManager::checkConfirmationCode(const QString& _email, const QString& _code)
{
    Q_UNUSED(_email)
    Q_UNUSED(_code)
    emit loginCompleted(false);
}

void CloudServiceManager::askAccountInfo()
{
    Domain::AccountInfo account;
    account.email = QStringLiteral("local@localhost");
    account.name = QStringLiteral("Local user");
    account.credits = std::numeric_limits<int>::max();
    Domain::SubscriptionInfo subscription;
    subscription.type = Domain::SubscriptionType::CreatorLifetime;
    account.subscriptions.append(subscription);
    emit accountInfoReceived(account);
}

void CloudServiceManager::setAccountInfo(const QString& _email, const QString& _name,
                                         const QString& _description,
                                         const QString& _subscriptionLanguage, bool _subscribed,
                                         const QByteArray& _avatar)
{
    Q_UNUSED(_description)
    Q_UNUSED(_subscriptionLanguage)
    Q_UNUSED(_subscribed)
    Domain::AccountInfo account;
    account.email = _email;
    account.name = _name;
    account.avatar = _avatar;
    account.credits = std::numeric_limits<int>::max();
    emit accountInfoReceived(account);
}

void CloudServiceManager::activatePaymentOption(const Domain::PaymentOption& _paymentOption)
{
    Q_UNUSED(_paymentOption)
}

void CloudServiceManager::activatePaymentOptionAsGift(const Domain::PaymentOption& _paymentOption,
                                                      const QString& _email,
                                                      const QString& _greeting)
{
    Q_UNUSED(_paymentOption)
    Q_UNUSED(_email)
    Q_UNUSED(_greeting)
    emit giftSent(tr("Gift request was accepted by the local compatibility shim."));
}

void CloudServiceManager::activatePromocode(const QString& _promocode)
{
    Q_UNUSED(_promocode)
    emit promocodeActivated(tr("Promocode request was accepted by the local compatibility shim."));
}

void CloudServiceManager::terminateSession(const QString& _sessionKey)
{
    Q_UNUSED(_sessionKey)
}

void CloudServiceManager::logout()
{
    emit disconnected();
}

void CloudServiceManager::askAvatar(const QString& _email)
{
    emit avatarRecieved(_email, {});
}

void CloudServiceManager::askNotifications()
{
    emit notificationsReceived({});
}

void CloudServiceManager::askTeams()
{
    emit teamsReceived({});
}

void CloudServiceManager::createTeam(const QString& _name, const QString& _description,
                                     const QByteArray& _avatar)
{
    Domain::TeamInfo team;
    team.id = 0;
    team.name = _name;
    team.description = _description;
    team.avatar = _avatar;
    emit teamCreated(team);
}

void CloudServiceManager::updateTeam(int _teamId, const QString& _name, const QString& _description,
                                     const QByteArray& _avatar)
{
    Domain::TeamInfo team;
    team.id = _teamId;
    team.name = _name;
    team.description = _description;
    team.avatar = _avatar;
    emit teamUpdated(team);
}

void CloudServiceManager::removeTeam(int _teamId)
{
    emit teamRemoved(_teamId);
}

void CloudServiceManager::exitFormTeam(int _teamId)
{
    emit teamRemoved(_teamId);
}

void CloudServiceManager::addTeamMember(int _teamId, const QString& _email,
                                        const QString& _nameForTeam, int _role)
{
    Q_UNUSED(_teamId)
    Q_UNUSED(_email)
    Q_UNUSED(_nameForTeam)
    Q_UNUSED(_role)
}

void CloudServiceManager::updateTeamMember(int _teamId, const QString& _email,
                                           const QString& _nameForTeam, int _role,
                                           bool _hasAccessToAllProjects,
                                           bool _allowGrantAccessToProjects)
{
    Q_UNUSED(_teamId)
    Q_UNUSED(_email)
    Q_UNUSED(_nameForTeam)
    Q_UNUSED(_role)
    Q_UNUSED(_hasAccessToAllProjects)
    Q_UNUSED(_allowGrantAccessToProjects)
}

void CloudServiceManager::removeTeamMember(int _teamId, const QString& _email)
{
    Q_UNUSED(_teamId)
    Q_UNUSED(_email)
}

void CloudServiceManager::askProjects()
{
    emit projectsReceived({});
}

void CloudServiceManager::createProject(const QString& _name, int _teamId)
{
    Domain::ProjectInfo project;
    project.id = 0;
    project.name = _name;
    project.teamId = _teamId;
    emit projectCreated(project);
}

void CloudServiceManager::updateProject(int _id, const QString& _name, const QString& _logline,
                                        const QByteArray& _cover)
{
    Domain::ProjectInfo project;
    project.id = _id;
    project.name = _name;
    project.logline = _logline;
    project.poster = _cover;
    emit projectUpdated(project);
}

void CloudServiceManager::removeProject(int _id)
{
    emit projectRemoved(_id);
}

void CloudServiceManager::unsubscribeFromProject(int _id)
{
    emit projectRemoved(_id);
}

void CloudServiceManager::addProjectCollaborator(int _projectId, const QString& _email, int _role,
                                                 const QHash<QUuid, int>& _permissions)
{
    Q_UNUSED(_projectId)
    Q_UNUSED(_email)
    Q_UNUSED(_role)
    Q_UNUSED(_permissions)
}

void CloudServiceManager::updateProjectCollaborator(int _projectId, const QString& _email,
                                                    int _role,
                                                    const QHash<QUuid, int>& _permissions)
{
    Q_UNUSED(_projectId)
    Q_UNUSED(_email)
    Q_UNUSED(_role)
    Q_UNUSED(_permissions)
}

void CloudServiceManager::removeProjectCollaborator(int _projectId, const QString& _email)
{
    Q_UNUSED(_projectId)
    Q_UNUSED(_email)
}

void CloudServiceManager::openStructure(int _projectId)
{
    Q_UNUSED(_projectId)
}

void CloudServiceManager::openProjectInfo(int _projectId)
{
    Q_UNUSED(_projectId)
}

void CloudServiceManager::openScreenplayDictionaries(int _projectId)
{
    Q_UNUSED(_projectId)
}

void CloudServiceManager::openDocument(int _projectId, Domain::DocumentObject* _document,
                                       const QByteArray& _draftSource)
{
    Q_UNUSED(_projectId)
    Q_UNUSED(_draftSource)
    if (_document != nullptr) {
        emit documentChangeAllowed(_document->uuid());
    }
}

void CloudServiceManager::openDocuments(int _projectId,
                                        const QVector<Domain::DocumentObject*>& _documents)
{
    Q_UNUSED(_projectId)
    Q_UNUSED(_documents)
}

void CloudServiceManager::closeProject(int _projectId)
{
    Q_UNUSED(_projectId)
}

void CloudServiceManager::closeDocument(int _projectId, const QUuid& _documentUuid)
{
    Q_UNUSED(_projectId)
    Q_UNUSED(_documentUuid)
}

void CloudServiceManager::startDocumentChange(int _projectId, const QUuid& _documentUuid)
{
    Q_UNUSED(_projectId)
    emit documentChangeAllowed(_documentUuid);
}

void CloudServiceManager::pushDocumentChange(int _projectId, const QUuid& _documentUuid,
                                             const QVector<Domain::DocumentChangeObject*>& _changes)
{
    Q_UNUSED(_projectId)
    Q_UNUSED(_changes)
    emit documentChangesPushed(_documentUuid);
}

void CloudServiceManager::pushDocumentChange(int _projectId, const QUuid& _documentUuid,
                                             const QByteArray& _content)
{
    Q_UNUSED(_projectId)
    Q_UNUSED(_content)
    emit documentChangesPushed(_documentUuid);
}

void CloudServiceManager::removeDocument(int _projectId, const QUuid& _documentUuid)
{
    Q_UNUSED(_projectId)
    Q_UNUSED(_documentUuid)
}

void CloudServiceManager::updateCursor(int _projectId, const QUuid& _documentUuid,
                                       const QByteArray& _cursorData)
{
    Q_UNUSED(_documentUuid)
    Q_UNUSED(_cursorData)
    emit cursorsChanged(_projectId, {});
}

void CloudServiceManager::sendDocumentToReview(int _projectId, const QUuid& _documentUuid,
                                               const QString& _draftName,
                                               const QString& _comment)
{
    Q_UNUSED(_projectId)
    Q_UNUSED(_documentUuid)
    Q_UNUSED(_draftName)
    Q_UNUSED(_comment)
}

void CloudServiceManager::askSessionStatistics(const QDateTime& _from)
{
    Q_UNUSED(_from)
    emit sessionStatisticsReceived({}, false);
}

void CloudServiceManager::pushSessionStatistics(
    const QVector<Domain::SessionStatistics>& _sessionStatistics)
{
    Q_UNUSED(_sessionStatistics)
}

void CloudServiceManager::aiRephraseText(const QString& _sourceText, const QString& _style)
{
    const auto prompt = QStringLiteral("Rephrase the following text in this style: %1\n\n%2")
                            .arg(_style, _sourceText);
    generateText(prompt, this, [this](const QString& _text) { emit textRephrased(_text); });
}

void CloudServiceManager::aiExpandText(const QString& _sourceText)
{
    const auto prompt = QStringLiteral("Expand the following text while preserving its meaning:\n\n%1")
                            .arg(_sourceText);
    generateText(prompt, this, [this](const QString& _text) { emit textExpanded(_text); });
}

void CloudServiceManager::aiShortenText(const QString& _sourceText)
{
    const auto prompt = QStringLiteral("Shorten the following text while preserving key meaning:\n\n%1")
                            .arg(_sourceText);
    generateText(prompt, this, [this](const QString& _text) { emit textShortened(_text); });
}

void CloudServiceManager::aiInsertText(const QString& _after, const QString& _before)
{
    const auto prompt = QStringLiteral("Write text that naturally connects these two passages.\n\n"
                                       "Before the insertion:\n%1\n\nAfter the insertion:\n%2")
                            .arg(_after, _before);
    generateText(prompt, this, [this](const QString& _text) { emit textInserted(_text); });
}

void CloudServiceManager::aiSummarizeText(const QString& _sourceText)
{
    const auto prompt = QStringLiteral("Summarize the following text:\n\n%1").arg(_sourceText);
    generateText(prompt, this, [this](const QString& _text) { emit textSummarizeed(_text); });
}

void CloudServiceManager::aiTranslateText(const QString& _text, const QString& _languageCode)
{
    const auto prompt = QStringLiteral("Translate the following text to %1. Return only the translation.\n\n%2")
                            .arg(_languageCode, _text);
    generateText(prompt, this, [this](const QString& _text) { emit textTranslated(_text); });
}

void CloudServiceManager::aiTranslateDocument(const QVector<QString>& _text,
                                              const QString& _languageCode,
                                              Domain::DocumentObjectType _type)
{
    Q_UNUSED(_type)
    auto result = QSharedPointer<QVector<QString>>::create();
    auto index = QSharedPointer<int>::create(0);
    auto translateNext = QSharedPointer<std::function<void()>>::create();
    *translateNext = [this, _text, _languageCode, result, index, translateNext] {
        if (*index >= _text.size()) {
            emit documentTranslated(*result);
            return;
        }
        const auto source = _text.at(*index);
        const auto prompt = QStringLiteral("Translate the following text to %1. Return only the translation.\n\n%2")
                                .arg(_languageCode, source);
        generateText(prompt, this, [this, result, index, translateNext](const QString& translation) {
            result->append(translation);
            ++(*index);
            (*translateNext)();
        });
    };
    (*translateNext)();
}

void CloudServiceManager::aiGenerateSynopsis(const QVector<QString>& _scenes, int _maxWordsPerScene,
                                             int _wordsRequired)
{
    const auto prompt = QStringLiteral("Write a synopsis from these scenes. Use up to %1 words per "
                                       "scene and about %2 words total.\n\n%3")
                            .arg(_maxWordsPerScene)
                            .arg(_wordsRequired)
                            .arg(_scenes.join("\n\n"));
    generateText(prompt, this, [this](const QString& _text) { emit synopsisGenerated(_text); });
}

void CloudServiceManager::aiGenerateNovel(const QVector<QString>& _scenes, int _wordsRequired)
{
    const auto prompt = QStringLiteral("Write novel prose from these scenes. Aim for about %1 words.\n\n%2")
                            .arg(_wordsRequired)
                            .arg(_scenes.join("\n\n"));
    generateText(prompt, this, [this](const QString& _text) { emit novelGenerated(_text); });
}

void CloudServiceManager::aiGenerateScript(const QVector<QString>& _chapters, int _wordsRequired)
{
    const auto prompt = QStringLiteral("Write a Fountain screenplay from these chapters. Aim for "
                                       "about %1 words.\n\n%2")
                            .arg(_wordsRequired)
                            .arg(_chapters.join("\n\n"));
    generateText(prompt, this, [this](const QString& _text) { emit scriptGenerated(_text); });
}

void CloudServiceManager::aiGenerateText(const QString& _promptPrefix, const QString& _prompt,
                                         const QString& _promptSuffix)
{
    generateText(joinedPrompt(_promptPrefix, _prompt, _promptSuffix), this,
                 [this](const QString& _text) { emit textGenerated(_text); });
}

void CloudServiceManager::aiGenerateImage(const QString& _promptPrefix, const QString& _prompt,
                                          const QString& _promptSuffix)
{
    Q_UNUSED(_promptPrefix)
    Q_UNUSED(_prompt)
    Q_UNUSED(_promptSuffix)
    emit imageGenerated({});
}

void CloudServiceManager::generateText(const QString& _prompt, const QObject* _context,
                                       const std::function<void(const QString&)>& _onSuccess)
{
    if (backend().compare(QStringLiteral("openai"), Qt::CaseInsensitive) == 0) {
        generateOpenAiCompatible(_prompt, _context, _onSuccess);
    } else if (backend().compare(QStringLiteral("stub"), Qt::CaseInsensitive) == 0) {
        QTimer::singleShot(0, this, [this, _prompt, _onSuccess] { _onSuccess(fallbackText(_prompt)); });
    } else {
        generateOllama(_prompt, _context, _onSuccess);
    }
}

void CloudServiceManager::generateOllama(const QString& _prompt, const QObject* _context,
                                         const std::function<void(const QString&)>& _onSuccess)
{
    QNetworkRequest request(QUrl(endpoint()));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));

    QJsonObject body;
    body.insert(QStringLiteral("model"), localModel());
    body.insert(QStringLiteral("prompt"), _prompt);
    body.insert(QStringLiteral("stream"), false);

    auto reply = m_network->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, _context, [this, reply, _prompt, _onSuccess] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            _onSuccess(fallbackText(_prompt));
            return;
        }
        const auto document = QJsonDocument::fromJson(reply->readAll());
        const auto text = document.object().value(QStringLiteral("response")).toString().trimmed();
        _onSuccess(text.isEmpty() ? fallbackText(_prompt) : text);
    });
}

void CloudServiceManager::generateOpenAiCompatible(
    const QString& _prompt, const QObject* _context,
    const std::function<void(const QString&)>& _onSuccess)
{
    QNetworkRequest request(QUrl(endpoint()));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));

    QJsonObject message;
    message.insert(QStringLiteral("role"), QStringLiteral("user"));
    message.insert(QStringLiteral("content"), _prompt);

    QJsonObject body;
    body.insert(QStringLiteral("model"), localModel());
    QJsonArray messages;
    messages.append(message);
    body.insert(QStringLiteral("messages"), messages);
    body.insert(QStringLiteral("stream"), false);

    auto reply = m_network->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, _context, [this, reply, _prompt, _onSuccess] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            _onSuccess(fallbackText(_prompt));
            return;
        }
        const auto document = QJsonDocument::fromJson(reply->readAll());
        const auto choices = document.object().value(QStringLiteral("choices")).toArray();
        const auto message = choices.isEmpty() ? QJsonObject{} : choices.first().toObject().value(
                                                                            QStringLiteral("message"))
                                                                            .toObject();
        const auto text = message.value(QStringLiteral("content")).toString().trimmed();
        _onSuccess(text.isEmpty() ? fallbackText(_prompt) : text);
    });
}

QString CloudServiceManager::fallbackText(const QString& _prompt) const
{
    Q_UNUSED(_prompt)
    return tr("Local LLM is unavailable. Start Ollama or set STARC_LOCAL_LLM_BACKEND, "
              "STARC_LOCAL_LLM_URL, and STARC_LOCAL_LLM_MODEL for your local endpoint.");
}

QString CloudServiceManager::localModel() const
{
    return envValue(kModelEnv, QString::fromLatin1(kDefaultModel));
}

QString CloudServiceManager::backend() const
{
    return envValue(kBackendEnv, QString::fromLatin1(kDefaultBackend));
}

QString CloudServiceManager::endpoint() const
{
    const auto fallback = backend().compare(QStringLiteral("openai"), Qt::CaseInsensitive) == 0
        ? QString::fromLatin1(kDefaultOpenAiUrl)
        : QString::fromLatin1(kDefaultOllamaUrl);
    return envValue(kUrlEnv, fallback);
}

} // namespace ManagementLayer
