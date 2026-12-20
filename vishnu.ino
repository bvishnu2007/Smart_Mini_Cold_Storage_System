#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// =====================================================
// WiFi
// =====================================================

const char* WIFI_SSID = "p";
const char* WIFI_PASSWORD = "123456789";

// =====================================================
// Telegram Bot
// =====================================================

#define BOT_TOKEN "8683783128:AAH0CyT2y_SfuzrBI0phNtQ0bz0zbncA438"
#define CHAT_ID   "6526735445"

WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

// Check Telegram messages every 1 second
unsigned long lastTelegramCheck = 0;
const unsigned long telegramInterval = 1000;


// =====================================================
// OLED
// =====================================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_SDA 21
#define OLED_SCL 22

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  -1
);


// =====================================================
// DHT11
// =====================================================

#define DHT_PIN 4
#define DHT_TYPE DHT11

DHT dht(DHT_PIN, DHT_TYPE);


// =====================================================
// MQ-135
// D0 = Digital Output
// =====================================================

#define MQ135_D0 34


// =====================================================
// LEDs
// =====================================================

#define GREEN_LED 15
#define RED_LED 2


// =====================================================
// RELAY
// =====================================================

#define RELAY_PIN 26

// Most relay modules are ACTIVE LOW
#define RELAY_ON  LOW
#define RELAY_OFF HIGH


// =====================================================
// BUZZER
// =====================================================

#define BUZZER_PIN 27


// =====================================================
// FAN TEMPERATURE LIMIT
// Fan ON at 32°C or above
// Buzzer ON at 32°C or above
// =====================================================

#define FAN_TEMP_LIMIT 32.0


// =====================================================
// TELEGRAM ALERT LIMITS
// =====================================================

#define TELEGRAM_TEMP_LIMIT 32.0
#define TELEGRAM_HUM_LIMIT 65.0


// =====================================================
// Telegram Alert Control
// =====================================================

bool alertSent = false;


// =====================================================
// Current Sensor Values
// These are used by /status
// =====================================================

float currentTemperature = 0.0;
float currentHumidity = 0.0;

int currentMQ135 = 0;

String currentAirStatus = "UNKNOWN";
String currentSystemStatus = "UNKNOWN";
String currentFanStatus = "OFF";
String currentBuzzerStatus = "OFF";


// =====================================================
// FUNCTION: Send Current Status
// =====================================================

void sendStatus(String chat_id) {

  // Read sensors again for latest status
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  int mq135Digital = digitalRead(MQ135_D0);


  // Check DHT
  if (isnan(temperature) || isnan(humidity)) {

    bot.sendMessage(
      chat_id,
      "DHT11 sensor reading failed!",
      ""
    );

    return;
  }


  // Update current values
  currentTemperature = temperature;
  currentHumidity = humidity;
  currentMQ135 = mq135Digital;


  // Determine fan and buzzer status
  if (temperature >= FAN_TEMP_LIMIT) {

    currentFanStatus = "ON";
    currentBuzzerStatus = "ON";

    currentSystemStatus = "DANGER";

  }
  else {

    currentFanStatus = "OFF";
    currentBuzzerStatus = "OFF";

    currentSystemStatus = "SAFE";
  }


  // Determine air quality
  if (mq135Digital == LOW) {

    currentAirStatus = "BAD";

  }
  else {

    currentAirStatus = "GOOD";
  }


  // ===================================================
  // Create Telegram Status Message
  // ===================================================

  String message = "";

  message += "SMART COLD STORAGE STATUS\n";
  message += "--------------------------\n\n";

  message += "Temperature: ";
  message += String(temperature, 1);
  message += " C\n";

  message += "Humidity: ";
  message += String(humidity, 1);
  message += " %\n\n";

  message += "Air Quality: ";
  message += currentAirStatus;
  message += "\n";

  message += "MQ-135 D0: ";
  message += String(mq135Digital);
  message += "\n\n";

  message += "Fan: ";
  message += currentFanStatus;
  message += "\n";

  message += "Buzzer: ";
  message += currentBuzzerStatus;
  message += "\n";

  message += "Relay: ";
  message += currentFanStatus;
  message += "\n";

  message += "System: ";
  message += currentSystemStatus;
  message += "\n\n";

  message += "Fan/Buzzer ON Limit: 32 C\n";
  message += "Humidity Alert: 65%";


  // Send message
  bot.sendMessage(
    chat_id,
    message,
    ""
  );
}


// =====================================================
// FUNCTION: Handle Telegram Messages
// =====================================================

void handleTelegramMessages(int numberOfMessages) {

  Serial.print("Messages received: ");
  Serial.println(numberOfMessages);


  for (int i = 0; i < numberOfMessages; i++) {

    String chat_id = bot.messages[i].chat_id;

    String text = bot.messages[i].text;

    String from_name = bot.messages[i].from_name;


    Serial.println("--------------------------");

    Serial.print("From: ");
    Serial.println(from_name);

    Serial.print("Message: ");
    Serial.println(text);


    // =================================================
    // /start
    // =================================================

    if (text == "/start") {

      String welcome = "";

      welcome += "SMART COLD STORAGE BOT\n\n";

      welcome += "Welcome ";

      if (from_name.length() > 0) {
        welcome += from_name;
      }

      welcome += "!\n\n";

      welcome += "Available commands:\n\n";

      welcome += "/status - Current system status\n";

      welcome += "/help - Show commands";


      bot.sendMessage(
        chat_id,
        welcome,
        ""
      );
    }


    // =================================================
    // /status
    // =================================================

    else if (text == "/status") {

      Serial.println("Status command received!");

      sendStatus(chat_id);
    }


    // =================================================
    // /help
    // =================================================

    else if (text == "/help") {

      String helpMessage = "";

      helpMessage += "SMART COLD STORAGE\n\n";

      helpMessage += "Commands:\n";

      helpMessage += "/status - Get current temperature, humidity, air quality and fan status\n";

      helpMessage += "/help - Show this help message\n";

      helpMessage += "/start - Start the bot";


      bot.sendMessage(
        chat_id,
        helpMessage,
        ""
      );
    }


    // =================================================
    // Unknown command
    // =================================================

    else {

      bot.sendMessage(
        chat_id,
        "Unknown command.\n\nSend /status to get the current system status.",
        ""
      );
    }
  }
}


// =====================================================
// SETUP
// =====================================================

void setup() {

  Serial.begin(115200);


  // ===================================================
  // WiFi
  // ===================================================

  WiFi.begin(
    WIFI_SSID,
    WIFI_PASSWORD
  );

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);

    Serial.print(".");
  }

  Serial.println();

  Serial.println("WiFi Connected!");

  Serial.print("IP Address: ");

  Serial.println(
    WiFi.localIP()
  );


  // ===================================================
  // Telegram HTTPS
  // ===================================================

  client.setInsecure();


  // ===================================================
  // I2C
  // ===================================================

  Wire.begin(
    OLED_SDA,
    OLED_SCL
  );


  // ===================================================
  // DHT11
  // ===================================================

  dht.begin();


  // ===================================================
  // LEDs
  // ===================================================

  pinMode(
    GREEN_LED,
    OUTPUT
  );

  pinMode(
    RED_LED,
    OUTPUT
  );


  // ===================================================
  // Relay
  // ===================================================

  pinMode(
    RELAY_PIN,
    OUTPUT
  );


  // ===================================================
  // MQ-135 D0
  // ===================================================

  pinMode(
    MQ135_D0,
    INPUT
  );


  // ===================================================
  // Buzzer
  // ===================================================

  pinMode(
    BUZZER_PIN,
    OUTPUT
  );


  // ===================================================
  // Initial State
  // ===================================================

  digitalWrite(
    GREEN_LED,
    LOW
  );

  digitalWrite(
    RED_LED,
    LOW
  );

  digitalWrite(
    RELAY_PIN,
    RELAY_OFF
  );

  digitalWrite(
    BUZZER_PIN,
    LOW
  );


  // ===================================================
  // OLED
  // ===================================================

  if (!display.begin(
        SSD1306_SWITCHCAPVCC,
        0x3C
      )) {

    Serial.println("OLED not found!");

    while (1);
  }


  // ===================================================
  // Startup OLED
  // ===================================================

  display.clearDisplay();

  display.setTextColor(
    SSD1306_WHITE
  );

  display.setTextSize(1);

  display.setCursor(
    20,
    10
  );

  display.println(
    "SMART COLD"
  );

  display.setCursor(
    25,
    25
  );

  display.println(
    "STORAGE"
  );

  display.setCursor(
    30,
    45
  );

  display.println(
    "SYSTEM"
  );

  display.display();

  delay(2000);


  // ===================================================
  // Telegram Startup Message
  // ===================================================

  Serial.println(
    "Sending Telegram startup message..."
  );

  bool startupSent = bot.sendMessage(
    CHAT_ID,

    "SMART COLD STORAGE SYSTEM\n\n"
    "ESP32 connected successfully.\n"
    "Send /status to check the current system status.",

    ""
  );


  if (startupSent) {

    Serial.println(
      "Telegram startup message SENT!"
    );

  }
  else {

    Serial.println(
      "Telegram startup message FAILED!"
    );
  }
}


// =====================================================
// LOOP
// =====================================================

void loop() {

  // ===================================================
  // Read DHT11
  // ===================================================

  float temperature =
    dht.readTemperature();

  float humidity =
    dht.readHumidity();


  // ===================================================
  // Read MQ-135
  // ===================================================

  int mq135Digital =
    digitalRead(MQ135_D0);


  // ===================================================
  // DHT Error
  // ===================================================

  if (
    isnan(temperature) ||
    isnan(humidity)
  ) {

    Serial.println(
      "DHT11 reading failed!"
    );


    // Safety: turn OFF fan and buzzer
    digitalWrite(
      RELAY_PIN,
      RELAY_OFF
    );

    digitalWrite(
      BUZZER_PIN,
      LOW
    );


    display.clearDisplay();

    display.setTextSize(1);

    display.setCursor(
      10,
      20
    );

    display.println(
      "DHT11 SENSOR"
    );

    display.setCursor(
      30,
      40
    );

    display.println(
      "ERROR!"
    );

    display.display();


    delay(2000);

    return;
  }


  // ===================================================
  // Save Current Values
  // ===================================================

  currentTemperature =
    temperature;

  currentHumidity =
    humidity;

  currentMQ135 =
    mq135Digital;


  // ===================================================
  // FAN / RELAY / BUZZER CONTROL
  //
  // Below 32°C:
  // Fan OFF
  // Buzzer OFF
  //
  // 32°C or above:
  // Fan ON
  // Buzzer ON
  // ===================================================

  String status;
  String fanStatus;


  if (
    temperature < FAN_TEMP_LIMIT
  ) {

    // ===============================
    // SAFE
    // ===============================

    status = "SAFE";

    fanStatus = "OFF";


    // Green LED ON
    digitalWrite(
      GREEN_LED,
      HIGH
    );


    // Red LED OFF
    digitalWrite(
      RED_LED,
      LOW
    );


    // Fan OFF
    digitalWrite(
      RELAY_PIN,
      RELAY_OFF
    );


    // Buzzer OFF
    digitalWrite(
      BUZZER_PIN,
      LOW
    );


    currentBuzzerStatus = "OFF";

  }

  else {

    // ===============================
    // DANGER
    // ===============================

    status = "DANGER";

    fanStatus = "ON";


    // Green LED OFF
    digitalWrite(
      GREEN_LED,
      LOW
    );


    // Red LED ON
    digitalWrite(
      RED_LED,
      HIGH
    );


    // Fan ON
    digitalWrite(
      RELAY_PIN,
      RELAY_ON
    );


    // Buzzer ON
    digitalWrite(
      BUZZER_PIN,
      HIGH
    );


    currentBuzzerStatus = "ON";
  }


  // Save status
  currentSystemStatus =
    status;

  currentFanStatus =
    fanStatus;


  // ===================================================
  // MQ-135 Status
  // ===================================================

  String airStatus;


  if (
    mq135Digital == LOW
  ) {

    airStatus = "BAD";

  }
  else {

    airStatus = "GOOD";
  }


  currentAirStatus =
    airStatus;


  // ===================================================
  // SERIAL MONITOR
  // ===================================================

  Serial.println();

  Serial.println(
    "============================"
  );

  Serial.print(
    "Temperature : "
  );

  Serial.print(
    temperature,
    1
  );

  Serial.println(
    " C"
  );


  Serial.print(
    "Humidity    : "
  );

  Serial.print(
    humidity,
    1
  );

  Serial.println(
    " %"
  );


  Serial.print(
    "MQ-135 D0   : "
  );

  Serial.println(
    mq135Digital
  );


  Serial.print(
    "Air Status  : "
  );

  Serial.println(
    airStatus
  );


  Serial.print(
    "Status      : "
  );

  Serial.println(
    status
  );


  Serial.print(
    "Fan         : "
  );

  Serial.println(
    fanStatus
  );


  Serial.print(
    "Buzzer      : "
  );

  Serial.println(
    currentBuzzerStatus
  );


  // ===================================================
  // TELEGRAM AUTOMATIC ALERT
  //
  // Temperature >= 32°C
  // OR
  // Humidity >= 57%
  // ===================================================

  if (
    temperature >= TELEGRAM_TEMP_LIMIT ||
    humidity >= TELEGRAM_HUM_LIMIT
  ) {

    if (!alertSent) {

      String message = "";

      message +=
        "SMART COLD STORAGE ALERT\n\n";


      message +=
        "Temperature: ";

      message +=
        String(
          temperature,
          1
        );

      message +=
        " C\n";


      message +=
        "Humidity: ";

      message +=
        String(
          humidity,
          1
        );

      message +=
        " %\n";


      message +=
        "Air Status: ";

      message +=
        airStatus;

      message +=
        "\n";


      message +=
        "Fan: ";

      message +=
        fanStatus;

      message +=
        "\n";


      message +=
        "Buzzer: ";

      message +=
        currentBuzzerStatus;

      message +=
        "\n\n";


      if (
        temperature >= TELEGRAM_TEMP_LIMIT
      ) {

        message +=
          "WARNING: Temperature is HIGH!\n";
      }


      if (
        humidity >= TELEGRAM_HUM_LIMIT
      ) {

        message +=
          "WARNING: Humidity is HIGH!\n";
      }


      message +=
        "\nPlease check the cold storage.";


      // Send alert
      Serial.println(
        "Sending Telegram alert..."
      );


      bool sent =
        bot.sendMessage(
          CHAT_ID,
          message,
          ""
        );


      if (sent) {

        Serial.println(
          "Telegram alert SENT!"
        );

        alertSent = true;

      }
      else {

        Serial.println(
          "Telegram alert FAILED!"
        );
      }
    }
  }


  // ===================================================
  // RESET ALERT
  // Both values must return below limits
  // ===================================================

  if (
    temperature < TELEGRAM_TEMP_LIMIT &&
    humidity < TELEGRAM_HUM_LIMIT
  ) {

    alertSent = false;
  }


  // ===================================================
  // TELEGRAM COMMAND CHECK
  // ===================================================

  if (
    millis() - lastTelegramCheck >
    telegramInterval
  ) {

    int numberOfMessages =
      bot.getUpdates(
        bot.last_message_received + 1
      );


    while (
      numberOfMessages
    ) {

      handleTelegramMessages(
        numberOfMessages
      );


      numberOfMessages =
        bot.getUpdates(
          bot.last_message_received + 1
        );
    }


    lastTelegramCheck =
      millis();
  }


  // ===================================================
  // OLED DISPLAY
  // ===================================================

  display.clearDisplay();

  display.setTextSize(1);


  // Title
  display.setCursor(
    0,
    0
  );

  display.println(
    "SMART COLD STORAGE"
  );


  // Line
  display.drawLine(
    0,
    10,
    127,
    10,
    SSD1306_WHITE
  );


  // ===================================================
  // Temperature
  // ===================================================

  display.setCursor(
    0,
    16
  );

  display.print(
    "Temp : "
  );

  display.print(
    temperature,
    1
  );

  display.println(
    " C"
  );


  // ===================================================
  // Humidity
  // ===================================================

  display.setCursor(
    0,
    28
  );

  display.print(
    "Hum  : "
  );

  display.print(
    humidity,
    1
  );

  display.println(
    " %"
  );


  // ===================================================
  // MQ-135
  // ===================================================

  display.setCursor(
    0,
    40
  );

  display.print(
    "Air  : "
  );

  display.println(
    airStatus
  );


  // ===================================================
  // Status
  // ===================================================

  display.setCursor(
    0,
    52
  );

  display.print(
    "Status: "
  );

  display.println(
    status
  );


  // Display
  display.display();


  // ===================================================
  // Wait
  // =====================================================

  delay(2000);
}