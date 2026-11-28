// Copie este arquivo para "firebase-config.js" e preencha com os dados do
// Console do Firebase > Configurações do projeto > Seus apps > App da Web.
// Esses valores identificam o projeto; a proteção vem do login e das regras
// do banco (firebase/database.rules.json).
export const firebaseConfig = {
  apiKey: "AIza...SUA_CHAVE",
  authDomain: "SEU-PROJETO.firebaseapp.com",
  databaseURL: "https://SEU-PROJETO-default-rtdb.firebaseio.com",
  projectId: "SEU-PROJETO",
  appId: "1:000000000000:web:0000000000000000"
};

// Mesmo DEVICE_ID do firmware (firmware/include/secrets.h)
export const DEVICE_ID = "wisdom-01";

// Sem atualização há mais que isso = dispositivo offline (placa envia a cada 5 s)
export const OFFLINE_APOS_MS = 15000;
