// Dashboard do Monitor de Conforto da Sala
// Firebase Authentication + Realtime Database (SDK modular via CDN)
import { initializeApp } from "https://www.gstatic.com/firebasejs/10.12.2/firebase-app.js";
import {
  getAuth, signInWithEmailAndPassword, onAuthStateChanged, signOut
} from "https://www.gstatic.com/firebasejs/10.12.2/firebase-auth.js";
import {
  getDatabase, ref, onValue, query, orderByChild, startAt, limitToLast, push, serverTimestamp
} from "https://www.gstatic.com/firebasejs/10.12.2/firebase-database.js";
import { firebaseConfig, DEVICE_ID, OFFLINE_APOS_MS } from "./firebase-config.js";

const app = initializeApp(firebaseConfig);
const auth = getAuth(app);
const db = getDatabase(app);
const BASE = `devices/${DEVICE_ID}`;

const $ = (id) => document.getElementById(id);
const esc = (t) => String(t ?? "").replace(/[&<>"']/g, (c) =>
  ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
const PERFIS = { estudos: "Sala de estudos", academia: "Academia", social: "Área social" };
const hora = (ms) => ms ? new Date(ms).toLocaleTimeString("pt-BR") : "-";
const dataHora = (ms) => ms ? new Date(ms).toLocaleString("pt-BR") : "-";

let offset = 0;            // diferença entre relógio local e do servidor
let ultimoVisto = 0;
let assinaturas = [];      // funções para cancelar listeners ao sair
let pararHistorico = null;
let pontosHistorico = [];
const graficos = {};

function aviso(texto) {
  const el = $("aviso");
  el.textContent = texto;
  el.hidden = false;
  clearTimeout(aviso.t);
  aviso.t = setTimeout(() => (el.hidden = true), 3000);
}

// ===================== Login =====================
$("form-login").addEventListener("submit", async (e) => {
  e.preventDefault();
  $("erro-login").textContent = "";
  try {
    await signInWithEmailAndPassword(auth, $("email").value, $("senha").value);
  } catch (err) {
    $("erro-login").textContent = "Não foi possível entrar: " + err.code;
  }
});
$("sair").addEventListener("click", () => signOut(auth));

onAuthStateChanged(auth, (user) => {
  assinaturas.forEach((parar) => parar());
  assinaturas = [];
  if (pararHistorico) { pararHistorico(); pararHistorico = null; }
  $("login").hidden = !!user;
  $("app").hidden = !user;
  if (user) {
    $("usuario").textContent = user.email;
    iniciar();
  }
});

// ===================== Tempo real (RF06) =====================
function iniciar() {
  assinaturas.push(onValue(ref(db, ".info/serverTimeOffset"), (s) => (offset = s.val() || 0)));

  assinaturas.push(onValue(ref(db, `${BASE}/latest`), (s) => {
    const l = s.val() || {};
    $("v-temp").textContent = l.temp ?? "--";
    $("v-umid").textContent = l.umid ?? "--";
    $("v-luz").textContent = l.luz ?? "--";
    $("v-ruido").textContent = l.ruido ?? "--";
    $("v-vib").textContent = l.vibracao ?? "--";
    $("v-conforto").textContent = l.conforto ?? "--";
    $("v-perfil").textContent = PERFIS[l.perfil] || "--";
    const nivel = l.nivel || "--";
    $("v-nivel").textContent = nivel;
    $("v-nivel").className = "nivel-" + nivel;
    $("v-ts").textContent = l.ts ? "lido às " + hora(l.ts) : "";

    // RF10: alarme sinalizado no dashboard
    const temAlarme = nivel === "alarme";
    $("banner-alarme").hidden = !temAlarme;
    $("alarme-tipo").textContent = l.alarme || "";
    $("alarme-rec").textContent = l.reconhecido ? "(reconhecido)" : "(não reconhecido)";
    $("btn-reconhecer-banner").hidden = !!l.reconhecido;
  }));

  assinaturas.push(onValue(ref(db, `${BASE}/status`), (s) => {
    const st = s.val() || {};
    ultimoVisto = st.lastSeen || 0;
    atualizarOnline();
  }));

  assinaturas.push(onValue(ref(db, `${BASE}/config`), (s) => {
    const c = s.val();
    if (!c) return;
    $("config-atual").textContent =
      `Perfil: ${PERFIS[c.perfil] || "-"}. Limites atuais: temperatura ${c.tempMin}–${c.tempMax} °C, umidade < ${c.umidMax}%, ` +
      `luz > ${c.luzMin} lux, ruído ${c.limRuido} (alterado por: ${c.origem || "-"} às ${hora(c.atualizadoEm)})`;
    if (c.perfil && document.activeElement !== $("cmd-perfil")) $("cmd-perfil").value = c.perfil;
    if (document.activeElement !== $("cmd-limite_ruido")) $("cmd-limite_ruido").value = c.limRuido;
    if (document.activeElement !== $("cmd-limite_temp")) $("cmd-limite_temp").value = c.tempMax;
  }));

  // Últimos comandos e confirmação (RF09)
  assinaturas.push(onValue(
    query(ref(db, `${BASE}/commands`), orderByChild("criadoEm"), limitToLast(10)),
    (s) => {
      const linhas = [];
      s.forEach((c) => { linhas.unshift(c.val()); });
      $("lista-comandos").innerHTML = linhas.map((c) => {
        const lat = c.executadoEm && c.criadoEm ? ((c.executadoEm - c.criadoEm) / 1000).toFixed(1) + " s" : "-";
        return `<tr><td>${hora(c.criadoEm)}</td><td>${esc(c.tipo)}: ${esc(c.valor)}</td>
          <td class="estado-${esc(c.estado)}">${esc(c.estado)}</td><td>${esc(c.resultado || "")}</td><td>${lat}</td></tr>`;
      }).join("");
    }));

  // Eventos
  assinaturas.push(onValue(
    query(ref(db, `${BASE}/events`), orderByChild("ts"), limitToLast(20)),
    (s) => {
      const linhas = [];
      s.forEach((c) => { linhas.unshift(c.val()); });
      $("lista-eventos").innerHTML = linhas.map((e) => {
        const rec = e.reconhecido === undefined ? "" :
          e.reconhecido ? `sim (${esc(e.reconhecidoPor || "")})` : "<b>não</b>";
        return `<tr><td>${hora(e.ts)}</td><td>${esc(e.tipo)}</td><td>${esc(e.valor)}</td><td>${rec}</td></tr>`;
      }).join("");
    }));

  assinarHistorico();
}

// Online/offline pelo tempo desde a última atualização
function atualizarOnline() {
  const agora = Date.now() + offset;
  const online = ultimoVisto && agora - ultimoVisto < OFFLINE_APOS_MS;
  const badge = $("status-dispositivo");
  badge.textContent = online ? "online" : "offline";
  badge.className = "badge " + (online ? "online" : "offline");
  $("visto").textContent = ultimoVisto ? "visto às " + dataHora(ultimoVisto) : "nunca visto";
}
setInterval(atualizarOnline, 1000);

// ===================== Comandos (RF08) =====================
async function enviarComando(tipo, valor) {
  try {
    await push(ref(db, `${BASE}/commands`), {
      tipo, valor, estado: "pendente",
      criadoEm: serverTimestamp(),
      criadoPor: auth.currentUser.email
    });
    aviso(`Comando "${tipo}" enviado. Aguardando a placa...`);
  } catch (err) {
    aviso("Erro ao enviar: " + err.code);
  }
}

document.querySelectorAll("[data-cmd]").forEach((btn) => {
  btn.addEventListener("click", () => {
    const tipo = btn.dataset.cmd;
    let valor = true;
    if (tipo === "led") valor = $("cmd-led").value;
    if (tipo === "perfil") valor = $("cmd-perfil").value;
    if (tipo === "mensagem") {
      valor = $("cmd-mensagem").value.trim();
      if (!valor) return aviso("Digite uma mensagem");
    }
    if (tipo === "limite_ruido" || tipo === "limite_temp") {
      valor = Number($("cmd-" + tipo).value);
      if (!Number.isFinite(valor)) return aviso("Valor inválido");
    }
    enviarComando(tipo, valor);
  });
});
$("btn-reconhecer-banner").addEventListener("click", () => enviarComando("reconhecer", true));

// ===================== Histórico (RF07) =====================
function criarGrafico(id, series) {
  return new Chart($(id), {
    type: "line",
    data: { labels: [], datasets: series.map(([label, cor]) => ({
      label, data: [], borderColor: cor, borderWidth: 2, pointRadius: 0, tension: 0.2
    })) },
    options: {
      animation: false, responsive: true, maintainAspectRatio: false,
      interaction: { mode: "index", intersect: false },
      plugins: { legend: { labels: { color: "#ccc" } } },
      scales: {
        x: { ticks: { color: "#888", maxTicksLimit: 8 }, grid: { color: "#222" } },
        y: { ticks: { color: "#888" }, grid: { color: "#222" } }
      }
    }
  });
}
graficos.clima = criarGrafico("g-clima", [["Temperatura (°C)", "#f97316"], ["Umidade (%)", "#38bdf8"]]);
graficos.luz = criarGrafico("g-luz", [["Luminosidade (lux aprox.)", "#facc15"]]);
graficos.ruido = criarGrafico("g-ruido", [["Ruído médio", "#a78bfa"], ["Ruído pico", "#f472b6"]]);

function assinarHistorico() {
  if (pararHistorico) pararHistorico();
  const periodo = Number($("periodo").value);
  const desde = Date.now() + offset - periodo;
  const q = query(ref(db, `${BASE}/history`), orderByChild("ts"), startAt(desde));
  pararHistorico = onValue(q, (s) => {
    pontosHistorico = [];
    s.forEach((c) => { pontosHistorico.push(c.val()); });
    desenharHistorico();
  });
}
$("periodo").addEventListener("change", assinarHistorico);

function desenharHistorico() {
  // reduz para no máximo ~500 pontos para o gráfico continuar leve
  const passo = Math.max(1, Math.ceil(pontosHistorico.length / 500));
  const pts = pontosHistorico.filter((_, i) => i % passo === 0);
  const longo = Number($("periodo").value) > 86400000;
  const rotulos = pts.map((p) => longo ? dataHora(p.ts).slice(0, 17) : hora(p.ts));
  const preencher = (g, ...campos) => {
    g.data.labels = rotulos;
    campos.forEach((campo, i) => (g.data.datasets[i].data = pts.map((p) => p[campo] ?? null)));
    g.update();
  };
  preencher(graficos.clima, "temp", "umid");
  preencher(graficos.luz, "luz");
  preencher(graficos.ruido, "ruidoMedio", "ruidoPico");
  $("qtd-pontos").textContent = `${pontosHistorico.length} registros no período`;
}

// Exportação CSV (desejável)
$("csv").addEventListener("click", () => {
  const cab = "data_hora,ts,temp,umid,luz,ruido_medio,ruido_pico,conforto";
  const linhas = pontosHistorico.map((p) =>
    [new Date(p.ts).toISOString(), p.ts, p.temp, p.umid, p.luz, p.ruidoMedio, p.ruidoPico, p.conforto].join(","));
  const blob = new Blob([[cab, ...linhas].join("\n")], { type: "text/csv" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = `historico-${DEVICE_ID}.csv`;
  a.click();
});
