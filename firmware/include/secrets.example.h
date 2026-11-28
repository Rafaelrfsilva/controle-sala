// Copie este arquivo para "secrets.h" (na mesma pasta) e preencha.
// O secrets.h está no .gitignore e NUNCA deve ir para o repositório.
#pragma once

// Rede Wi-Fi (precisa ser 2,4 GHz, sem página de login)
#define WIFI_SSID      "NOME_DA_REDE"
#define WIFI_PASSWORD  "SENHA_DA_REDE"

// Firebase: Configurações do projeto > Geral > "Chave de API da Web"
#define FIREBASE_API_KEY      "AIza...SUA_CHAVE"
// Realtime Database: URL sem "/" no final
#define FIREBASE_DATABASE_URL "https://SEU-PROJETO-default-rtdb.firebaseio.com"

// Usuário criado em Authentication > Users só para a placa
#define FIREBASE_USER_EMAIL     "placa@exemplo.com"
#define FIREBASE_USER_PASSWORD  "senha-da-placa"

// Identificador do dispositivo no banco (devices/<DEVICE_ID>)
#define DEVICE_ID "wisdom-01"
