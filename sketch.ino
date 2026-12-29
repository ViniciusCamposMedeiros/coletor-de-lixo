#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

const char* ssid = "Wokwi-GUEST";
const char* senha = "";

const char* supabaseUrl = "";
const char* apiKey = "";

// Pinos dos 5 sensores ultrassônicos: a posição 0 é o container 1
const int trigPins[5] = {2, 5, 18, 19, 21};
const int echoPins[5] = {4, 16, 17, 34, 39};

// Último estado confirmado de cada container (0 = vazio, 1 = cheio)
int estadoAtual[5] = {0, 0, 0, 0, 0}; 

// Limites em cm. Entre os dois, o container mantém o estado anterior (histerese)
const int LIMITE_CHEIO = 130;
const int LIMITE_VAZIO = 140;

// Envia o estado de um container para a tabela no Supabase
void supabase(int id_sensor, int estado) {
    if (WiFi.status() == WL_CONNECTED) {
        WiFiClientSecure client;
        client.setInsecure(); // não valida o certificado: só para simulação

        HTTPClient http;
        
        // Identifica o container na URL (ex.: ?id=eq.1)
        String urlDinamica = String(supabaseUrl) + "?id=eq." + String(id_sensor);
        http.begin(client, urlDinamica); 
        
        http.addHeader("Content-Type", "application/json");
        http.addHeader("apikey", apiKey);
        http.addHeader("Authorization", "Bearer " + String(apiKey));
        
        // Atualiza a linha se o id já existir, em vez de criar outra
        http.addHeader("Prefer", "resolution=merge-duplicates");
        
        String Json = "{\"id\":" + String(id_sensor) + ",\"status\":" + String(estado) + "}";
        
        int httpResponseCode = http.POST(Json);
        
        Serial.print("Supabase (Container ");
        Serial.print(id_sensor);
        Serial.print(") - HTTP Code: ");
        Serial.println(httpResponseCode);
        
        if (httpResponseCode > 0) {
            String response = http.getString();
        } else {
            Serial.printf("Erro na requisição: %s\n", http.errorToString(httpResponseCode).c_str());
        }
        
        http.end();
    } else {
        Serial.println("Erro: WiFi não está conectado.");
    }
}

// Mede a distância em cm do sensor 1 a 5. Retorna -1 se não houver resposta
float medirDistancia(int sensor) { 
    int index = sensor - 1;
    long duration; 

    digitalWrite(trigPins[index], LOW); 
    delayMicroseconds(2);
    digitalWrite(trigPins[index], HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPins[index], LOW);

    // Espera o eco por no máximo 30 ms, para não travar com sensor desconectado
    duration = pulseIn(echoPins[index], HIGH, 30000);

    if (duration == 0) return -1;

    return duration * 0.034 / 2; // som a 0,034 cm/us, dividido por 2 (ida e volta)
}

// Converte a distância em estado: 1 = cheio, 0 = vazio, -1 = leitura inválida
int classificarEstado(float distancia, int sensor) {
    int index = sensor - 1;

    if (distancia < 0) return -1;

    if (distancia < LIMITE_CHEIO)
        return 1;
    else if (distancia > LIMITE_VAZIO)
        return 0;
    else
        return estadoAtual[index]; // entre os limites: mantém o estado
}

void setup() {
    Serial.begin(9600); 
    
    for(int i = 0; i < 5; i++) {
        pinMode(trigPins[i], OUTPUT);
        pinMode(echoPins[i], INPUT);
    }

    WiFi.begin(ssid, senha);
    Serial.print("Conectando ao Wi-Fi");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWi-Fi Conectado com Sucesso!");
}

void loop() { 
    for (int sensor = 1; sensor <= 5; sensor++) {
        Serial.printf("\n--- Verificando Container %d ---\n", sensor);
        
        int v1, v2, v3; 
        int tentativas = 0;
        bool leituraValida = false;

        // Até 3 tentativas por container, com 3 leituras em cada uma
        while (tentativas < 3) {
            v1 = classificarEstado(medirDistancia(sensor), sensor); 
            delay(300); 

            v2 = classificarEstado(medirDistancia(sensor), sensor); 
            delay(300); 

            v3 = classificarEstado(medirDistancia(sensor), sensor); 

            if (v1 == -1 || v2 == -1 || v3 == -1) {
                Serial.println("Erro de leitura no sensor, repetindo...");
                tentativas++;
                continue;
            }

            // Só aceita o estado quando as três leituras concordam
            if (v1 == v2 && v2 == v3) { 
                int index = sensor - 1;
                estadoAtual[index] = v1;
                
                supabase(sensor, estadoAtual[index]);
                
                leituraValida = true;
                break;
            }

            Serial.println("Leituras inconsistentes, repetindo..."); 
            tentativas++;
        }

        if (!leituraValida) {
            Serial.printf("Falha ao confirmar o Container %d. Pulando para o próximo...\n", sensor);
        }
    }

    Serial.println("\nTodos os containers verificados. Aguardando próximo ciclo...");
    delay(5000);
}
