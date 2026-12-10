#include "client.hpp"

#include <pulsar/Client.h>
#include <pulsar/FileLoggerFactory.h>
#include <ruby/thread.h>

#include <iostream>

#include "logger.hpp"
#include "util.hpp"
#include "vector.hpp"

namespace pulsar_rb {

ClientConfiguration::ClientConfiguration() : _config() {
}

void ClientConfiguration::setAuthFromToken(const std::string &token) {
  _config.setAuth(pulsar::AuthToken::createWithToken(token));
}

void ClientConfiguration::setAuthFromOAuth2Params(const std::string &authParamsString) {
  _config.setAuth(pulsar::AuthOauth2::create(authParamsString));
}

int ClientConfiguration::getOperationTimeoutSeconds() {
  return _config.getOperationTimeoutSeconds();
}

void ClientConfiguration::setOperationTimeoutSeconds(int timeout) {
  _config.setOperationTimeoutSeconds(timeout);
}

int ClientConfiguration::getIOThreads() {
  return _config.getIOThreads();
}

void ClientConfiguration::setIOThreads(int threads) {
  _config.setIOThreads(threads);
}

int ClientConfiguration::getMessageListenerThreads() {
  return _config.getMessageListenerThreads();
}

void ClientConfiguration::setMessageListenerThreads(int threads) {
  _config.setMessageListenerThreads(threads);
}

int ClientConfiguration::getConcurrentLookupRequest() {
  return _config.getConcurrentLookupRequest();
}

void ClientConfiguration::setConcurrentLookupRequest(int n) {
  _config.setConcurrentLookupRequest(n);
}

void ClientConfiguration::setLogConfFilePath(const std::string& path) {
  _config.setLogger(new pulsar::FileLoggerFactory(pulsar::Logger::LEVEL_INFO, path));
}

void ClientConfiguration::setSilentLogging(bool enable) {
  // The logger can only be set once, so if it's already on we cannot disable it.
  if (silentLogging) {
    if (!enable) {
      throw Rice::Exception(rb_eArgError, "silent_logging can only be set once");
    }
  }

  if (enable) {
    silentLogging = true;
    std::unique_ptr<LoggerFactory> loggerFactory = SilentLoggerFactory::create();
    _config.setLogger(loggerFactory.release());
  }
}

bool ClientConfiguration::getSilentLogging() {
  return silentLogging;
}

bool ClientConfiguration::isUseTls() const {
  return useTls;
}

void ClientConfiguration::setUseTls(bool enable) {
  useTls = enable;
}

std::string ClientConfiguration::getTlsTrustCertsFilePath() {
  return tlsTrustCertsFilePath;
}

void ClientConfiguration::setTlsTrustCertsFilePath(const std::string& path) {
  tlsTrustCertsFilePath = path;
  _config.setTlsTrustCertsFilePath(path);
}

bool ClientConfiguration::isTlsAllowInsecureConnection() {
  return _config.isTlsAllowInsecureConnection();
}

void ClientConfiguration::setTlsAllowInsecureConnection(bool enable) {
  _config.setTlsAllowInsecureConnection(enable);
}

bool ClientConfiguration::isValidateHostName() {
  return _config.isValidateHostName();
}

void ClientConfiguration::setValidateHostName(bool enable) {
  _config.setValidateHostName(enable);
}

static std::string maybe_enable_tls(const std::string& url, bool use_tls) {
  if (!use_tls) {
    return url;
  }
  if (url.substr(0, 9) == "pulsar://") {
    return "pulsar+ssl://" + url.substr(9);
  }
  if (url.substr(0, 7) == "http://") {
    return "https://" + url.substr(7);
  }
  if (url.substr(0, 13) == "pulsar+ssl://" || url.substr(0, 8) == "https://") {
    return url;
  }
  std::cerr << "Warning: use_tls is set but the broker URL scheme isn't "
               "pulsar://, pulsar+ssl://, http://, or https:// - TLS was "
               "not applied: " << url << std::endl;
  return url;
}

Client::Client(Rice::String service_url, const ClientConfiguration& config)
  : _client(maybe_enable_tls(service_url.str(), config.isUseTls()), config._config) {
}

typedef struct {
  pulsar::Client& client;
  const std::string& topic;
  const pulsar::ProducerConfiguration& config;
  pulsar::Producer producer;
  pulsar::Result result;
} client_create_producer_task;

void* client_create_producer_worker(void* taskPtr) {
  client_create_producer_task& task = *(client_create_producer_task*)taskPtr;
  task.result = task.client.createProducer(task.topic, task.config, task.producer);
  return nullptr;
}

Producer Client::create_producer(Rice::String topicArg, const ProducerConfiguration& config) {
  // topicArg.str() touches the Ruby API, so it has to happen here, before
  // the GVL is released, not inside the no-GVL worker.
  const std::string topic = topicArg.str();
  client_create_producer_task task = { _client, topic, config };
  rb_thread_call_without_gvl(&client_create_producer_worker, &task, RUBY_UBF_IO, nullptr);
  CheckResult(task.result);
  return Producer(task.producer);
}

typedef struct {
  pulsar::Client& client;
  const std::vector<std::string>& topics;
  const std::string& subscriptionName;
  const pulsar::ConsumerConfiguration& config;
  pulsar::Consumer consumer;
  pulsar::Result result;
} client_subscribe_task;

void* client_subscribe_worker(void* taskPtr) {
  client_subscribe_task& task = *(client_subscribe_task*)taskPtr;

  if (task.topics.size() == 1) {
    // Skip the MultiTopicsConsumer if there's only one.
    task.result = task.client.subscribe(task.topics[0], task.subscriptionName, task.config, task.consumer);
  } else {
    task.result = task.client.subscribe(task.topics, task.subscriptionName, task.config, task.consumer);
  }
  return nullptr;
}

Consumer Client::subscribe(Rice::Array topicsArray, Rice::String subscriptionNameArg, const ConsumerConfiguration& config) {
  // Converting the Ruby array/string and validating them touches the Ruby
  // API, so it has to happen here, before the GVL is released, not inside
  // the no-GVL worker.
  const std::vector<std::string> topics = Rice::detail::From_Ruby<std::vector<std::string>>().convert(topicsArray.value());
  if (topics.empty()) {
    throw Rice::Exception(rb_eArgError, "Must have at least one topic");
  }
  const std::string subscriptionName = subscriptionNameArg.str();

  client_subscribe_task task = { _client, topics, subscriptionName, config };
  rb_thread_call_without_gvl(&client_subscribe_worker, &task, RUBY_UBF_IO, nullptr);
  CheckResult(task.result);
  return Consumer(task.consumer);
}

typedef struct {
  pulsar::Client& client;
  pulsar::Result result;
} client_close_task;

void* client_close_worker(void* taskPtr) {
  client_close_task& task = *(client_close_task*)taskPtr;
  task.result = task.client.close();
  return nullptr;
}

void Client::close() {
  client_close_task task = { _client };
  rb_thread_call_without_gvl(&client_close_worker, &task, RUBY_UBF_IO, nullptr);
  CheckResult(task.result);
}

}

using namespace Rice;

void bind_client(Module& module) {
  define_class_under<pulsar_rb::Client>(module, "Client")
    .define_constructor(Constructor<pulsar_rb::Client, const std::string&, const pulsar_rb::ClientConfiguration&>())
    .define_method("create_producer", &pulsar_rb::Client::create_producer)
    .define_method("subscribe", &pulsar_rb::Client::subscribe)
    .define_method("close", &pulsar_rb::Client::close)
    ;

  define_class_under<pulsar_rb::ClientConfiguration>(module, "ClientConfiguration")
    .define_constructor(Constructor<pulsar_rb::ClientConfiguration>())
    .define_method("authentication_token=", &pulsar_rb::ClientConfiguration::setAuthFromToken)
    .define_method("authentication_oauth2_params=", &pulsar_rb::ClientConfiguration::setAuthFromOAuth2Params)
    .define_method("operation_timeout_seconds", &pulsar_rb::ClientConfiguration::getOperationTimeoutSeconds)
    .define_method("operation_timeout_seconds=", &pulsar_rb::ClientConfiguration::setOperationTimeoutSeconds)
    .define_method("io_threads", &pulsar_rb::ClientConfiguration::getIOThreads)
    .define_method("io_threads=", &pulsar_rb::ClientConfiguration::setIOThreads)
    .define_method("message_listener_threads", &pulsar_rb::ClientConfiguration::getMessageListenerThreads)
    .define_method("message_listener_threads=", &pulsar_rb::ClientConfiguration::setMessageListenerThreads)
    .define_method("concurrent_lookup_requests", &pulsar_rb::ClientConfiguration::getConcurrentLookupRequest)
    .define_method("concurrent_lookup_requests=", &pulsar_rb::ClientConfiguration::setConcurrentLookupRequest)
    .define_method("log_conf_file_path=", &pulsar_rb::ClientConfiguration::setLogConfFilePath)
    .define_method("silent_logging?", &pulsar_rb::ClientConfiguration::getSilentLogging)
    .define_method("silent_logging=", &pulsar_rb::ClientConfiguration::setSilentLogging)
    .define_method("use_tls?", &pulsar_rb::ClientConfiguration::isUseTls)
    .define_method("use_tls=", &pulsar_rb::ClientConfiguration::setUseTls)
    .define_method("tls_trust_certs_file_path", &pulsar_rb::ClientConfiguration::getTlsTrustCertsFilePath)
    .define_method("tls_trust_certs_file_path=", &pulsar_rb::ClientConfiguration::setTlsTrustCertsFilePath)
    .define_method("tls_allow_insecure_connection?", &pulsar_rb::ClientConfiguration::isTlsAllowInsecureConnection)
    .define_method("tls_allow_insecure_connection=", &pulsar_rb::ClientConfiguration::setTlsAllowInsecureConnection)
    .define_method("tls_validate_hostname?", &pulsar_rb::ClientConfiguration::isValidateHostName)
    .define_method("tls_validate_hostname=", &pulsar_rb::ClientConfiguration::setValidateHostName)
    ;
}
