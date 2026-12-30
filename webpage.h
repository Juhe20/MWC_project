#pragma once
#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta name="theme-color" content="#e9faf6">
  <title>Elevator Tracker</title>

  <style>
    :root {
      --background: #eafaf6; --card: #fff; --text: #064b45;
      --muted: #52716d; --accent: #117d72; --soft: #b7eee4;
      --tip: #c9f5ec; --border: #d7eee8;
    }

    * { box-sizing: border-box; }
    body {
      margin: 0; min-height: 100vh; padding: 22px 16px 30px;
      background: linear-gradient(160deg, #f1fffc, var(--background) 72%, #d7f5ee);
      color: var(--text); font-family: system-ui, -apple-system, sans-serif;
    }
    .app { width: 100%; max-width: 470px; margin: 0 auto; }
    header { display: flex; align-items: center; gap: 13px; margin: 12px 4px 25px; }
    .header-content { flex: 1; }
    .test-button {
      padding: 8px 10px; border: 1px solid var(--border); border-radius: 12px;
      background: var(--card); color: var(--text); font: inherit; font-size: 12px;
      font-weight: 700; cursor: pointer;
    }
    .logo {
      width: 48px; height: 48px; flex: 0 0 48px; display: grid; place-items: center;
      border: 2px solid var(--text); border-radius: 12px; font-size: 25px; font-weight: 700;
    }
    .brand { font-size: 22px; font-weight: 750; letter-spacing: -0.5px; }
    .main-card {
      padding: 30px 18px 26px; border: 1px solid rgba(9, 90, 80, 0.06);
      border-radius: 28px; background: var(--card); box-shadow: 0 8px 26px rgba(13, 91, 79, 0.06);
      text-align: center;
    }
    .people-icon { height: 86px; display: flex; align-items: center; justify-content: center; }
    .people-icon svg { width: 160px; height: 82px; fill: var(--accent); }
    .status { margin: 10px 0 5px; color: var(--accent); font-size: clamp(36px, 10vw, 48px); font-weight: 800; line-height: 1.1; }
    .count { margin: 5px 0; font-size: clamp(23px, 6vw, 29px); font-weight: 750; }
    .subtext { margin-top: 7px; color: var(--muted); font-size: 16px; }
    .destination { margin-top: 20px; color: var(--muted); font-size: 15px; }
    .floor-buttons { display: grid; grid-template-columns: repeat(4, 1fr); gap: 9px; margin-top: 10px; }
    .floor-button {
      min-height: 56px; border: 1px solid var(--border); border-radius: 13px;
      background: var(--card); color: var(--text); font: inherit; font-size: 20px;
      font-weight: 750; cursor: pointer;
    }
    .floor-button[aria-pressed="true"] {
      border-color: var(--accent); background: var(--accent); color: #fff;
    }
    .eta { margin: 12px 0 0; font-size: 16px; font-weight: 650; line-height: 1.5; white-space: pre-line; }
    .tip { margin: 18px 0; padding: 17px 15px; border-radius: 25px; background: var(--tip); text-align: center; font-size: 15px; font-weight: 700; }
    .chart-card { margin-top: 18px; padding: 18px 16px 15px; border-radius: 25px; background: var(--card); box-shadow: 0 8px 26px rgba(13, 91, 79, 0.05); }
    .chart-title { margin: 0 0 17px; font-size: 17px; font-weight: 750; }
    #activity-chart { height: 145px; display: flex; align-items: flex-end; justify-content: space-between; gap: 6px; padding: 0 2px; border-bottom: 1px solid var(--border); }
    .bar-container { height: 100%; min-width: 0; flex: 1; display: flex; flex-direction: column; align-items: center; justify-content: flex-end; gap: 7px; }
    .bar-area { width: 100%; flex: 1; display: flex; align-items: flex-end; }
    .activity-bar { width: 100%; min-height: 3px; border-radius: 7px 7px 2px 2px; background: var(--soft); }
    .activity-bar.latest { background: var(--accent); }
    .bar-label { padding-bottom: 7px; color: var(--muted); font-size: 10px; white-space: nowrap; }
    .empty-history { width: 100%; align-self: center; padding: 20px 8px; color: var(--muted); font-size: 14px; text-align: center; }
    footer { display: flex; align-items: center; gap: 11px; margin: 22px 5px 0; font-size: 14px; }
    .clock { font-size: 27px; line-height: 1; }
    .footer-label { color: var(--muted); font-size: 13px; }
    #last-updated { margin-top: 2px; font-weight: 750; }
    .offline { color: #b42318 !important; }

    body.busy {
      --accent: #d99a00; --soft: #f7d77f; --tip: #fff0bd;
      --text: #624400; --muted: #76643a; --border: #f1e4be;
    }
    body.crowded {
      --accent: #cf3038; --soft: #f5a2a5; --tip: #ffdcdd;
      --text: #741b20; --muted: #805054; --border: #f2d5d6;
    }
  </style>
</head>

<body class="normal">
  <main class="app">
    <header>
      <div class="logo" aria-hidden="true">&#8597;</div>
      <div class="header-content">
        <div class="brand">Elevator Tracker</div>
      </div>
      <button class="test-button" id="crowd-test" type="button" aria-label="Cycle crowd status test mode">Test: Live</button>
    </header>

    <section class="main-card">
      <div class="people-icon" aria-hidden="true">
        <svg viewBox="0 0 180 90" xmlns="http://www.w3.org/2000/svg">
          <circle cx="48" cy="22" r="16"/><path d="M16 79c1-23 13-36 32-36s31 13 32 36z"/>
          <circle cx="132" cy="22" r="16"/><path d="M100 79c1-23 13-36 32-36s32 13 32 36z"/>
          <circle cx="90" cy="15" r="18"/><path d="M52 82c2-29 16-46 38-46s36 17 38 46z"/>
        </svg>
      </div>
      <div class="status" id="traffic-status">Starting</div>
      <div class="count"><span id="active-device-count">--</span> active devices</div>
      <div class="subtext">Detected near the elevator</div>
      <div class="destination">Select a floor</div>
      <div class="floor-buttons" role="group" aria-label="Select destination floor">
        <button class="floor-button" type="button" data-floor="2" aria-pressed="false">2</button>
        <button class="floor-button" type="button" data-floor="3" aria-pressed="false">3</button>
        <button class="floor-button" type="button" data-floor="4" aria-pressed="false">4</button>
        <button class="floor-button" type="button" data-floor="5" aria-pressed="false">5</button>
      </div>
      <p class="eta" id="arrival-estimate" aria-live="polite"></p>
    </section>

    <div class="tip">Tip: Check whether the stairs are quicker if you're in a hurry.</div>

    <section class="chart-card">
      <h2 class="chart-title">BLE activity over the last hour</h2>
      <div id="activity-chart">
        <div class="empty-history">Collecting activity history. First sample in 5 minutes.</div>
      </div>
    </section>

    <footer>
      <div class="clock" aria-hidden="true">&#9719;</div>
      <div>
        <div class="footer-label">Last updated</div>
        <div id="last-updated">Waiting for first scan...</div>
      </div>
    </footer>
  </main>

  <script>
    const countElement = document.getElementById("active-device-count");
    const statusElement = document.getElementById("traffic-status");
    const updatedElement = document.getElementById("last-updated");
    const chartElement = document.getElementById("activity-chart");
    const crowdTestButton = document.getElementById("crowd-test");
    const floorButtons = document.querySelectorAll(".floor-button");
    const arrivalEstimate = document.getElementById("arrival-estimate");
    const crowdStates = ["live", "normal", "busy", "crowded"];
    let crowdTestMode = "live";
    let liveStatus = "normal";
    let destinationFloor = null;

    function formatDuration(seconds) {
      const minutes = Math.floor(seconds / 60);
      const remainingSeconds = seconds % 60;
      if (minutes === 0) return remainingSeconds + " seconds";
      if (remainingSeconds === 0) return minutes + (minutes === 1 ? " minute" : " minutes");
      return minutes + " min " + remainingSeconds + " sec";
    }

    function updateArrivalEstimate() {
      if (destinationFloor === null) {
        arrivalEstimate.textContent = "Select a floor to see the estimated times.";
        return;
      }

      const floor = destinationFloor;
      const status = crowdTestMode === "live" ? liveStatus : crowdTestMode;
      const floorTravelSeconds = (floor - 1) * 8;
      const elevatorEstimate = status === "crowded"
        ? "+2 min"
        : formatDuration(floorTravelSeconds + (status === "busy" ? 32 * 2 : 0));
      const stairsSeconds = (floor - 1) * 15;
      arrivalEstimate.textContent = "Estimated time with elevator: " + elevatorEstimate +
        "\nEstimated time with stairs: " + formatDuration(stairsSeconds);
    }

    function updateDisplayedStatus() {
      const displayedStatus = crowdTestMode === "live" ? liveStatus : crowdTestMode;
      document.body.className = displayedStatus;
      if (displayedStatus === "crowded") statusElement.textContent = "Crowded";
      else if (displayedStatus === "busy") statusElement.textContent = "Busy";
      else statusElement.textContent = "Normal";
      updateArrivalEstimate();
    }

    crowdTestButton.addEventListener("click", () => {
      const currentIndex = crowdStates.indexOf(crowdTestMode);
      crowdTestMode = crowdStates[(currentIndex + 1) % crowdStates.length];
      crowdTestButton.textContent = crowdTestMode === "live"
        ? "Test: Live"
        : "Test: " + crowdTestMode.charAt(0).toUpperCase() + crowdTestMode.slice(1);
      updateDisplayedStatus();
    });

    floorButtons.forEach(button => {
      button.addEventListener("click", () => {
        destinationFloor = Number(button.dataset.floor);
        floorButtons.forEach(floorButton => {
          floorButton.setAttribute("aria-pressed", String(floorButton === button));
        });
        updateArrivalEstimate();
      });
    });

    function updateChart(values) {
      chartElement.innerHTML = "";

      if (!values || values.length === 0) {
        chartElement.innerHTML = '<div class="empty-history">Collecting activity history. First sample in 5 minutes.</div>';
        return;
      }

      const maxValue = Math.max(1, ...values);

      values.forEach((value, index) => {
        const container = document.createElement("div");
        container.className = "bar-container";

        const area = document.createElement("div");
        area.className = "bar-area";

        const bar = document.createElement("div");
        bar.className = index === values.length - 1 ? "activity-bar latest" : "activity-bar";
        bar.style.height = Math.max(3, value / maxValue * 100) + "%";
        bar.title = value + " active devices";
        area.appendChild(bar);

        const label = document.createElement("div");
        label.className = "bar-label";
        label.textContent = "-" + ((values.length - index) * 5) + "m";

        container.appendChild(area);
        container.appendChild(label);
        chartElement.appendChild(container);
      });
    }

    async function refreshStatus() {
      try {
        const response = await fetch("/api/status", { cache: "no-store" });
        const data = await response.json();

        countElement.textContent = data.active_devices;
        liveStatus = data.status;
        updateDisplayedStatus();
        updatedElement.classList.remove("offline");
        updatedElement.textContent = data.updated_ago_s <= 1
          ? "Just now"
          : data.updated_ago_s + " seconds ago";

        updateChart(data.history);
      } catch (error) {
        updatedElement.textContent = "Unable to reach ESP32";
        updatedElement.classList.add("offline");
      }
    }

    refreshStatus();
    updateArrivalEstimate();
    setInterval(refreshStatus, 10000);
  </script>
</body>
</html>
)HTML";