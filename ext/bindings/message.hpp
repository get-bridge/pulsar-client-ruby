#ifndef __PULSAR_RUBY_CLIENT_MESSAGE_HPP
#define __PULSAR_RUBY_CLIENT_MESSAGE_HPP

#include <rice/rice.hpp>
#include <rice/stl.hpp>
#include <pulsar/Client.h>

namespace pulsar_rb {
  class MessageId {
  public:
    pulsar::MessageId _msgId;
    MessageId(const pulsar::MessageId& msgId) : _msgId(msgId) {};

    Rice::String toString();
  };

  class Message {
  public:
    pulsar::Message _msg;
    bool received = true; // received from consumer rather than built with builder
    Message(const pulsar::Message& msg) : _msg(msg) {};
    Message(const std::string& data, Rice::Hash opts);

    Rice::String getData();
    MessageId getMessageId();
    Rice::Hash getProperties();
    Rice::String getPartitionKey();
    Rice::String getOrderingKey();
    Rice::Object getTopicName();
  };
};

void bind_message(Rice::Module& module);

#endif
