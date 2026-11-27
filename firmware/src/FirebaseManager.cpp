#include "FirebaseManager.h"
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

FirebaseManager::FirebaseManager(const char *ssid, const char *password, const char *api_key, const char *database_url)
{
    this->ssid = ssid;
    this->password = password;
    this->api_key = api_key;
    this->database_url = database_url;

    this->dataQueue = xQueueCreate(10, sizeof(RaceData));
}

void FirebaseManager::begin()
{
    Serial.println("A iniciar o módulo de rede (Wi-Fi em background)...");
    WiFi.begin(ssid, password);

    xTaskCreate(
        this->networkTask,
        "FirebaseTask",
        8192,
        this,
        1,
        NULL);
}

void FirebaseManager::publishRaceResult(const RaceData &data)
{
    if (xQueueSend(dataQueue, &data, pdMS_TO_TICKS(50)) != pdTRUE)
    {
        Serial.println("Aviso: Fila do Firebase cheia, resultado descartado.");
    }
}

void FirebaseManager::networkTask(void *parameter)
{
    FirebaseManager *instance = (FirebaseManager *)parameter;

    while (WiFi.status() != WL_CONNECTED)
    {
        vTaskDelay(500 / portTICK_PERIOD_MS);
    }
    Serial.println("\nWi-Fi Ligado!");

    instance->config.api_key = instance->api_key;
    instance->config.database_url = instance->database_url;

    if (Firebase.signUp(&instance->config, &instance->auth, "", ""))
    {
        Serial.println("Autenticação no Firebase bem-sucedida!");
        instance->firebaseReady = true;
    }
    else
    {
        Serial.printf("Erro no Firebase: %s\n", instance->config.signer.signupError.message.c_str());
    }

    instance->config.token_status_callback = tokenStatusCallback;
    Firebase.begin(&instance->config, &instance->auth);
    Firebase.reconnectWiFi(true);

    RaceData receivedData;

    while (true)
    {
        if (xQueueReceive(instance->dataQueue, &receivedData, portMAX_DELAY) == pdTRUE)
        {
            if (Firebase.ready() && instance->firebaseReady)
            {
                String winner = "DRAW";
                long diffMs = 0;

                if (receivedData.carA_false_start && receivedData.carB_false_start)
                {
                    winner = "NONE_FALSE_START";
                }
                else if (receivedData.carA_false_start)
                {
                    winner = "CAR_B";
                }
                else if (receivedData.carB_false_start)
                {
                    winner = "CAR_A";
                }
                else if (receivedData.carA_total_ms < receivedData.carB_total_ms)
                {
                    winner = "CAR_A";
                    diffMs = (long)receivedData.carB_total_ms - (long)receivedData.carA_total_ms;
                }
                else if (receivedData.carB_total_ms < receivedData.carA_total_ms)
                {
                    winner = "CAR_B";
                    diffMs = (long)receivedData.carA_total_ms - (long)receivedData.carB_total_ms;
                }

                FirebaseJson json;
                json.set("device_id", "esp32c3_gate_01");
                json.set("race_event", "drag_2cars");
                json.set("race_status", "FINISHED");
                json.set("carA_total_ms", (int)receivedData.carA_total_ms);
                json.set("carB_total_ms", (int)receivedData.carB_total_ms);
                json.set("carA_reaction_ms", (int)receivedData.carA_reaction_ms);
                json.set("carB_reaction_ms", (int)receivedData.carB_reaction_ms);
                json.set("carA_false_start", receivedData.carA_false_start);
                json.set("carB_false_start", receivedData.carB_false_start);
                json.set("winner", winner);
                json.set("diff_ms", (int)diffMs);

                String historyPath = "/races/race_" + String(millis());

                Serial.print("A enviar dados da bateria para a nuvem... ");

                bool okHistory = Firebase.RTDB.setJSON(&instance->fbdo, historyPath.c_str(), &json);
                bool okLatest = Firebase.RTDB.setJSON(&instance->fbdo, "/latest_race", &json);

                if (okHistory && okLatest)
                {
                    Serial.println("SUCESSO!");
                }
                else
                {
                    Serial.println("FALHOU: " + instance->fbdo.errorReason());
                }
            }
            else
            {
                Serial.println("Firebase não está pronto. Dado descartado.");
            }
        }
        vTaskDelay(10 / portTICK_PERIOD_MS);
    }
}