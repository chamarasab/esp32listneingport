<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>UNO Temperature Monitor</title>
  <link rel="preconnect" href="https://fonts.googleapis.com">
  <link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
  <link href="https://fonts.googleapis.com/css2?family=Space+Grotesk:wght@400;500;700&display=swap" rel="stylesheet">
  <link href="https://cdn.jsdelivr.net/npm/bootstrap@5.3.3/dist/css/bootstrap.min.css" rel="stylesheet">
  <style>
    html, body { height: 100%; }
    body {
      margin: 0;
      font-family: 'Space Grotesk', 'Segoe UI', sans-serif;
      background:
        radial-gradient(circle at 12% 15%, rgba(56, 189, 248, 0.42), transparent 38%),
        radial-gradient(circle at 88% 80%, rgba(59, 130, 246, 0.40), transparent 40%),
        linear-gradient(135deg, #0b1220, #111827 45%, #1e293b);
      display: flex;
      align-items: center;
      justify-content: center;
      overflow: hidden;
      color: #e2e8f0;
    }
    body::before,
    body::after {
      content: '';
      position: fixed;
      border-radius: 999px;
      filter: blur(54px);
      z-index: -1;
      animation: floatOrb 9s ease-in-out infinite;
    }
    body::before {
      width: 230px;
      height: 230px;
      left: -40px;
      top: 8%;
      background: rgba(34, 211, 238, 0.44);
    }
    body::after {
      width: 280px;
      height: 280px;
      right: -70px;
      bottom: 2%;
      background: rgba(59, 130, 246, 0.38);
      animation-delay: 1.3s;
    }
    .app-shell { width: 100%; }
    .card {
      border: 1px solid rgba(148, 163, 184, 0.22);
      background: linear-gradient(160deg, rgba(15, 23, 42, 0.74), rgba(30, 41, 59, 0.62));
      backdrop-filter: blur(14px);
      box-shadow: 0 18px 45px rgba(2, 6, 23, 0.42);
    }
    .title-wrap {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 1rem;
    }
    .app-title {
      color: #f8fafc;
      text-shadow: 0 0 22px rgba(56, 189, 248, 0.28);
    }
    .chip {
      border: 1px solid rgba(34, 211, 238, 0.45);
      background: rgba(8, 47, 73, 0.42);
      color: #67e8f9;
      padding: 0.25rem 0.7rem;
      border-radius: 999px;
      font-size: 0.78rem;
      letter-spacing: 0.04em;
      text-transform: uppercase;
    }
    .metric {
      background: linear-gradient(155deg, rgba(15, 23, 42, 0.75), rgba(30, 41, 59, 0.45));
      border: 1px solid rgba(125, 211, 252, 0.2);
    }
    .insight {
      border: 1px solid rgba(125, 211, 252, 0.25);
      background: rgba(15, 23, 42, 0.4);
      color: #e2e8f0;
      border-radius: 0.9rem;
      padding: 0.8rem 0.9rem;
      font-size: 0.92rem;
    }
    .feel-emoji {
      display: inline-flex;
      align-items: center;
      justify-content: center;
      width: 1.6rem;
      height: 1.6rem;
      margin-right: 0.45rem;
      border-radius: 999px;
      background: rgba(15, 23, 42, 0.7);
      border: 1px solid rgba(125, 211, 252, 0.3);
      font-size: 0.95rem;
      vertical-align: -0.1rem;
    }
    .metric .mini {
      font-size: 0.72rem;
      color: #7dd3fc;
      text-transform: uppercase;
      letter-spacing: 0.06em;
    }
    .sensor-value {
      font-size: 2.45rem;
      font-weight: 700;
      line-height: 1;
      color: #f8fafc;
      text-shadow: 0 0 20px rgba(56, 189, 248, 0.28);
    }
    .meta {
      font-size: 0.88rem;
      color: #94a3b8;
    }
    .meta-strong {
      color: #cbd5e1;
    }
    #status {
      border: 1px solid rgba(148, 163, 184, 0.22);
    }
    @keyframes floatOrb {
      0%, 100% { transform: translateY(0px); }
      50% { transform: translateY(12px); }
    }
    @media (max-width: 575px) {
      .sensor-value {
        font-size: 2rem;
      }
    }
  </style>
</head>
<body>
  <main class="app-shell container">
    <div class="row justify-content-center">
      <div class="col-12 col-md-8 col-lg-6">
        <div class="card rounded-4">
          <div class="card-body p-4 p-md-5">
            <div class="title-wrap mb-2">
              <h1 class="h3 mb-0 app-title">Temperature Monitor</h1>
              <span class="chip">Realtime</span>
            </div>
            <p class="meta mb-4">Live telemetry from local bridge</p>

            <div class="row g-3 mb-3">
              <div class="col-6">
                <div class="metric p-3 rounded-3">
                  <div class="meta">Temperature</div>
                  <div id="tempC" class="sensor-value">--</div>
                  <div class="meta meta-strong">&deg;C</div>
                </div>
              </div>
              <div class="col-6">
                <div class="metric p-3 rounded-3">
                  <div class="meta">Temperature</div>
                  <div id="tempF" class="sensor-value">--</div>
                  <div class="meta meta-strong">&deg;F</div>
                </div>
              </div>
              <div class="col-6">
                <div class="metric p-3 rounded-3">
                  <div class="meta">Humidity</div>
                  <div id="hum" class="sensor-value">--</div>
                  <div class="meta meta-strong">%</div>
                </div>
              </div>
              <div class="col-6">
                <div class="metric p-3 rounded-3">
                  <div class="meta">Humidity Ratio</div>
                  <div id="humRatio" class="sensor-value">--</div>
                  <div class="meta meta-strong">g/kg dry air</div>
                </div>
              </div>
              <div class="col-6">
                <div class="metric p-3 rounded-3">
                  <div class="meta">Dew Point</div>
                  <div id="dew" class="sensor-value">--</div>
                  <div class="meta meta-strong">&deg;C</div>
                </div>
              </div>
              <div class="col-6">
                <div class="metric p-3 rounded-3">
                  <div class="meta">Heat Index</div>
                  <div id="heat" class="sensor-value">--</div>
                  <div class="meta meta-strong">&deg;C</div>
                </div>
              </div>
            </div>

            <div id="insight" class="insight mb-3">Reading live climate pattern...</div>

            <div class="d-flex justify-content-between align-items-center">
              <span id="status" class="badge text-bg-secondary">Loading...</span>
              <span id="updated" class="meta">--</span>
            </div>
            <div class="mt-2 meta" id="source">Source: /temp/get_data.php</div>
          </div>
        </div>
      </div>
    </div>
  </main>

  <script src="https://code.jquery.com/jquery-3.7.1.min.js"></script>
  <script>
    (function () {
      $.ajaxSetup({ cache: false });

      function toNumber(v) {
        const n = Number(v);
        return Number.isFinite(n) ? n : null;
      }

      function cToF(c) {
        return (c * 9 / 5) + 32;
      }

      function saturationPressureHpa(tempC) {
        return 6.112 * Math.exp((17.67 * tempC) / (tempC + 243.5));
      }

      function dewPointC(tempC, rh) {
        const a = 17.27;
        const b = 237.7;
        const gamma = (a * tempC) / (b + tempC) + Math.log(rh / 100);
        return (b * gamma) / (a - gamma);
      }

      function humidityRatioGKg(tempC, rh) {
        const p = 1013.25;
        const pv = (rh / 100) * saturationPressureHpa(tempC);
        return 621.97 * pv / (p - pv);
      }

      function heatIndexC(tempC, rh) {
        const f = cToF(tempC);
        if (f < 80 || rh < 40) return tempC;
        const hiF = -42.379 + 2.04901523 * f + 10.14333127 * rh - 0.22475541 * f * rh
          - 0.00683783 * f * f - 0.05481717 * rh * rh + 0.00122874 * f * f * rh
          + 0.00085282 * f * rh * rh - 0.00000199 * f * f * rh * rh;
        return (hiF - 32) * 5 / 9;
      }

      function feelsLikeInfo(tempC, rh) {
        if (tempC < 20) {
          return { emoji: '🥶', label: 'Freezing', text: 'Below 20 C. Bundle up, this feels freezing.' };
        }
        if (tempC >= 20 && tempC <= 23) {
          return { emoji: '🧊', label: 'Cold', text: 'I can feel cold right now.' };
        }
        if (tempC >= 24 && tempC < 27) {
          return { emoji: '🌤️', label: 'Bit Cool', text: '24 to 27 C. A bit cool and gentle.' };
        }

        const humidText = rh >= 75 ? 'Humidity is high, so it may feel heavier.' : 'Air feels balanced and average.';
        return { emoji: '😌', label: 'Average', text: '27 C and above. Average comfort zone. ' + humidText };
      }

      function humidityStatusInfo(rh) {
        if (rh < 30) {
          return { emoji: '🏜️', label: 'Very Dry', text: 'Air is very dry. Stay hydrated and consider a humidifier.' };
        }
        if (rh < 40) {
          return { emoji: '🌵', label: 'Dry', text: 'Air is a bit dry. Skin and eyes may feel it.' };
        }
        if (rh <= 60) {
          return { emoji: '🌿', label: 'Comfortable', text: 'Humidity is in the ideal range. Feels fresh and balanced.' };
        }
        if (rh <= 75) {
          return { emoji: '💧', label: 'Humid', text: 'Air is getting humid. May feel a bit sticky.' };
        }
        return { emoji: '🌊', label: 'Very Humid', text: 'Very high humidity. Air feels heavy and muggy.' };
      }

      function buildInsightHtml(info, humInfo) {
        const tempLine = '<span class="feel-emoji" aria-hidden="true">' + info.emoji + '</span>'
          + '<strong>' + info.label + ':</strong> ' + info.text;
        const humLine = '<br><span class="feel-emoji" aria-hidden="true">' + humInfo.emoji + '</span>'
          + '<strong>' + humInfo.label + ':</strong> ' + humInfo.text;
        return tempLine + humLine;
      }

      function fixedOrDash(v, d) {
        return Number.isFinite(v) ? v.toFixed(d) : '--';
      }

      function renderError(msg) {
        $('#status').removeClass().addClass('badge text-bg-danger').text(msg);
        $('#insight').html('<span class="feel-emoji" aria-hidden="true">⚠️</span><strong>Offline:</strong> Insight unavailable while sensor is offline.');
      }

      function renderOk(d) {
        const tempC = toNumber(d.temperature_c);
        const rh = toNumber(d.humidity);

        $('#tempC').text(fixedOrDash(tempC, 1));
        $('#tempF').text(fixedOrDash(Number.isFinite(tempC) ? cToF(tempC) : null, 1));
        $('#hum').text(fixedOrDash(rh, 0));

        if (Number.isFinite(tempC) && Number.isFinite(rh) && rh > 0 && rh <= 100) {
          const ratio = humidityRatioGKg(tempC, rh);
          const dew = dewPointC(tempC, rh);
          const heat = heatIndexC(tempC, rh);
          const info = feelsLikeInfo(tempC, rh);
          const humInfo = humidityStatusInfo(rh);

          $('#humRatio').text(fixedOrDash(ratio, 1));
          $('#dew').text(fixedOrDash(dew, 1));
          $('#heat').text(fixedOrDash(heat, 1));
          $('#insight').html(buildInsightHtml(info, humInfo));
        } else {
          $('#humRatio').text('--');
          $('#dew').text('--');
          $('#heat').text('--');
          $('#insight').html('<span class="feel-emoji" aria-hidden="true">📡</span><strong>Syncing:</strong> Collecting stable readings from sensor...');
        }

        if (d.source === 'push-cache') {
          $('#status').removeClass().addClass('badge text-bg-success').text('Live: Mac receiver');
        } else {
          $('#status').removeClass().addClass('badge text-bg-success').text('Live: UNO ' + (d.link || 'UNKNOWN'));
        }
        const ts = d.received_at ? new Date(d.received_at) : new Date();
        $('#updated').text('Updated: ' + ts.toLocaleTimeString());
        if (d.uno_url) {
          $('#source').text('Source: ' + d.uno_url + ' via /temp/get_data.php');
        }
      }

      function poll() {
        $.getJSON('get_data.php')
          .done(function (d) {
            if (d && d.ok) {
              renderOk(d);
            } else {
              renderError((d && d.error) ? d.error : 'Invalid payload');
            }
          })
          .fail(function () {
            renderError('UNO offline');
          });
      }

      poll();
      setInterval(poll, 3000);
    })();
  </script>
</body>
</html>
