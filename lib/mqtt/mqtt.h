#ifndef MQTT_H
#define MQTT_H

#include <PubSubClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "secrets_esp32.h"

// Connection functions
bool connectToAWSIoT();
void reconnectAWSIoT();

// Topic subscription functions
bool subscribeTopic(const char* topic);
bool subscribeMultipleTopics(const char* topics[], int topicCount);

// Message handling
void handleMessage(char* topic, byte* payload, unsigned int length);
void publishMessage(const char* topic, const char* message);

// Client management
void mqttLoop();
bool isClientConnected();

// Get MQTT client instance
PubSubClient& getMQTTClient();

#endif // MQTT_H