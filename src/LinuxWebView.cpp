#include "LinuxWebView.h"
#include <QWebEngineView>
#include <QWebEnginePage>
#include <QWebChannel>
#include <QJsonDocument>
#include <QString>
#include <QByteArray>
#include <QJsonObject>
#include <QJsonParseError>
#include <iostream>
namespace {
QJsonObject errorResponse(const QString& requestId, const QString& error) {
  return QJsonObject{{"type", "bridge.error"},
                     {"requestId", requestId},
                     {"success", false},
                     {"error", error}};
}

class Bridge : public QObject {
  Q_OBJECT
public:
  using QObject::QObject;
public slots:
  void postMessage(const QString& jsonText) {
  QJsonParseError parseError;
  const QJsonDocument doc =
      QJsonDocument::fromJson(jsonText.toUtf8(), &parseError);
  QJsonObject response;

  if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
    response = errorResponse("", "Invalid JSON request");
  } else {
    const QJsonObject request = doc.object();
    const auto typeValue = request.value("type");
    const auto idValue = request.value("requestId");
    const auto payloadValue = request.value("payload");

    const QString type = typeValue.toString();
    const QString requestId = idValue.toString();
    const bool validType = typeValue.isString() && !type.trimmed().isEmpty();
    const bool validId = idValue.isString() && !requestId.trimmed().isEmpty();
    const bool validPayload = payloadValue.isObject();
    const QString responseId = validId ? requestId : QString();

    if (!validType || !validId || !validPayload) {
      std::cout << "Request structure is invalid.\n";
      response = errorResponse(responseId, "Invalid request structure");
    } else if (type == "bridge.ping") {
      std::cout << "Valid bridge.ping request: " << requestId.toStdString()
                << '\n';
      response = QJsonObject{
          {"type", "bridge.ping.result"},
          {"requestId", requestId},
          {"success", true},
          {"data", QJsonObject{{"message", "GX Backend Connected!"}}}};
    } else {
      std::cout << "Unsupported request type: " << type.toStdString() << '\n';
      response = errorResponse(requestId, "Unsupported request type");
    }
  }

    emit message(QString::fromUtf8(QJsonDocument(response).toJson(QJsonDocument::Compact)));
  }
signals:
  void message(const QString& json);
};
}
QWidget* createLinuxWebView(QWidget* parent) {
  auto* view = new QWebEngineView(parent);
  auto* channel = new QWebChannel(view->page());
  channel->registerObject("gxBridge", new Bridge(channel));
  view->page()->setWebChannel(channel);
  view->setHtml(QString::fromUtf8(R"GXHTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<title>GX WebView2 Bridge</title>
<style>
  body { background:#101827; color:#f1f5f9; font-family:Arial,sans-serif;
         text-align:center; padding:80px 20px; }
  h1 { color:#38bdf8; }
  .panel { background:#1e293b; padding:30px; border-radius:14px;
           max-width:500px; margin:auto; }
  button { background:#38bdf8; color:#101827; padding:12px 24px;
           border:0; border-radius:8px; cursor:pointer; }
  #status { margin:24px 0; overflow-wrap:anywhere; }
</style>
</head>
<body>
<div class="panel">
  <h1>GX Desktop</h1>
  <p>Qt WebEngine + Qt + C++17</p>
  <p id="status">HTML loaded successfully.</p>
  <button onclick="sendTestRequest()">Test JSON Connection</button>
</div>
<script src="qrc:///qtwebchannel/qwebchannel.js">});
</script>
<script>
new QWebChannel(qt.webChannelTransport, function(channel) {
  const bridge = channel.objects.gxBridge;
  window.chrome = window.chrome || {};
  window.chrome.webview = { postMessage: request => bridge.postMessage(JSON.stringify(request)), addEventListener: (type, fn) => bridge.message.connect(json => fn({data: JSON.parse(json)})) };
  let nextRequestId = 1;
  let pendingRequestId = null;
  window.sendTestRequest = function() {
    if (!window.chrome?.webview) {
      document.getElementById('status').textContent = 'WebView2 bridge unavailable';
      return;
    }
    const request = {
      type: 'bridge.ping',
      requestId: 'req-' + nextRequestId++,
      payload: { message: 'Hello from GX Frontend!' }
    };
    pendingRequestId = request.requestId;
    document.getElementById('status').textContent = 'Waiting for backend response...';
    window.chrome.webview.postMessage(request);
  }
  window.chrome.webview.addEventListener('message', function(event) {
    const response = event.data;
    const status = document.getElementById('status');
    if (!response || typeof response !== 'object') {
      status.textContent = 'Invalid backend response';
      return;
    }
    if (response.requestId !== pendingRequestId) {
      status.textContent = 'Unexpected response ID';
      return;
    }
    if (response.type === 'bridge.ping.result' && response.success === true &&
        typeof response.data?.message === 'string') {
      status.textContent = response.data.message;
    } else if (response.type === 'bridge.error' && response.success === false) {
      status.textContent = typeof response.error === 'string'
        ? response.error : 'Unknown backend error';
    } else {
      status.textContent = 'Unexpected backend response';
    }
    pendingRequestId = null;
  });
});
</script>
</body>
</html>
)GXHTML"));
  return view;
}
#include "LinuxWebView.moc"
