// Scurtatura: $("id") in loc de document.getElementById("id").
const $ = id => document.getElementById(id);

// ============================================================
// 1. SINCRONIZARE SLIDER <-> CAMP NUMERIC
// ============================================================
function bindControlPair(sliderId, inputId) {
  const slider = $(sliderId);
  const input = $(inputId);
  if (!slider || !input) return;

  // numarul de zecimale, dedus din atributul step al slider-ului
  const decimals = (slider.step.split(".")[1] || "").length;

  slider.addEventListener("input", () => {
    input.value = parseFloat(slider.value).toFixed(decimals);
  });

  input.addEventListener("change", () => {
    let val = parseFloat(input.value);
    const min = parseFloat(slider.min);
    const max = parseFloat(slider.max);

    if (isNaN(val)) val = min;
    val = Math.max(min, Math.min(max, val));

    input.value = val;
    slider.value = val;
  });
}

// ============================================================
// 2. CITIREA VALORILOR DIN INTERFATA
// ============================================================
function getUIParameters() {
  return {
    setpoint: parseFloat($("setpointInput").value),
    kp: parseFloat($("kpInput").value),
    ki: parseFloat($("kiInput").value),
    kd: parseFloat($("kdInput").value)
  };
}

// Seteaza slider-ul si campul numeric pentru "setpoint", "kp", "ki" sau "kd"
function setControl(name, value) {
  const slider = $(name + "Slider");
  const input = $(name + "Input");
  if (!slider || !input || typeof value !== "number") return;

  const decimals = (slider.step.split(".")[1] || "").length;
  slider.value = value;
  input.value = value.toFixed(decimals);
}

// ============================================================
// 3. WEBSOCKET
// ============================================================
var Socket;

// Indicatorul de conexiune din antet (punct verde/rosu)
function setConnection(online) {
  if ($("connBadge")) $("connBadge").classList.toggle("online", online);
  if ($("connState")) $("connState").textContent = online ? "Connected" : "Disconnected";
}

function init() {
  Socket = new WebSocket('ws://' + window.location.hostname + ':81/');

  Socket.onopen = function () { console.log("WebSocket connected!"); setConnection(true); };
  Socket.onmessage = function (event) { processCommand(event); };
  Socket.onerror = function (error) { console.log("WebSocket error:", error); };
  Socket.onclose = function () { console.log("WebSocket disconnected!"); setConnection(false); };
}

// ESP32 -> Browser
function processCommand(event) {
  let obj;
  try {
    obj = JSON.parse(event.data);
  } catch (e) {
    console.log("JSON invalid:", event.data);
    return;
  }

  if (obj.type === "params") {
    // valorile acceptate de placa -> actualizam sliderele
    setControl("setpoint", obj.setpoint);
    setControl("kp", obj.kp);
    setControl("ki", obj.ki);
    setControl("kd", obj.kd);
  } else if (obj.type === "status") {
    // doar afisare: nu atinge sliderele
    if ($("errValue") && typeof obj.error === "number") {
      $("errValue").textContent = obj.error.toFixed(2);
    }
    if (obj.mode) {
      if ($("modeState")) $("modeState").textContent = "Mode: " + obj.mode;
      if ($("modeBadge")) $("modeBadge").classList.toggle("manual", obj.mode === "MANUAL");
    }
  }

  console.log("Received:", event.data);
}

// Browser -> ESP32
function buttonSend() {
  if (!Socket || Socket.readyState !== WebSocket.OPEN) {
    console.log("WebSocket inchis, nu trimit");
    return;
  }

  const params = getUIParameters();
  Socket.send(JSON.stringify(params));
  console.log("Sent:", params);
}

// ============================================================
// 4. INITIALIZARE
// ============================================================
window.addEventListener("DOMContentLoaded", () => {
  bindControlPair("setpointSlider", "setpointInput");
  bindControlPair("kpSlider", "kpInput");
  bindControlPair("kiSlider", "kiInput");
  bindControlPair("kdSlider", "kdInput");

  const btnApply = $("btnApply");
  if (btnApply) btnApply.addEventListener("click", buttonSend);
});

window.onload = init;