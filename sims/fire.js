// FireDetectionAlarm.ino: flame, smoke and heat can each raise the alarm. It holds for 10 s.
const SMOKE_ALARM = 1200, SMOKE_CLEAR = 1000, SMOKE_MISSING = 20, HEAT_ALARM_C = 57, WARMUP_MS = 60000, HOLD_MS = 10000;

export default {
  speed: 3,
  note: 'Time runs 3 times faster here. Unplug the screen while the alarm sounds: it keeps sounding.',
  controls: [
    { type: 'switch', id: 'flame', label: 'Flame in front of the sensor', value: false },
    { type: 'range', id: 'smoke', label: 'Smoke sensor signal', min: 0, max: 2500, step: 10, value: 620, unit: 'mV' },
    { type: 'range', id: 'warmth', label: 'Temperature', min: 10, max: 80, value: 28, unit: '°C' },
    { type: 'switch', id: 'dht', label: 'Heat sensor connected', value: true },
    { type: 'switch', id: 'screen', label: 'Screen connected', value: true },
  ],
  create: () => ({ uptime: 48000, flameCount: 0, flame: false, smoke: false, heat: false, alarm: false, lastTrigger: 0, temperature: NaN, screen: [[], false], nextFast: 0, nextSlow: 0, buzz: false }),
  step(s, c, dt, now) {
    s.uptime += dt * 1000;
    if (now >= s.nextFast) {
      s.nextFast = now + 50;
      s.flameCount = c.flame ? Math.min(s.flameCount + 1, 3) : 0;
      s.flame = s.flameCount === 3;
      s.smoke = s.uptime >= WARMUP_MS && c.smoke > (s.smoke ? SMOKE_CLEAR : SMOKE_ALARM);
      if (s.flame || s.smoke || s.heat) { s.alarm = true; s.lastTrigger = now; }
      else if (s.alarm && now - s.lastTrigger >= HOLD_MS) s.alarm = false;
      s.buzz = s.alarm && Math.floor(now / 250) % 2 === 0;
    }
    if (now >= s.nextSlow) {
      s.nextSlow = now + 2000;
      s.temperature = c.dht ? c.warmth : NaN;
      s.heat = s.temperature >= HEAT_ALARM_C;
      s.screen = c.screen ? draw(s, c) : [[], false];
    }
    if (!c.screen) s.screen = [[], false];
  },
  outputs: (s) => [['Buzzer', s.buzz], ['Red LED', s.alarm, '#c8553d']],
  mount(stage, { oled }, s) {
    const show = oled(stage);
    return () => show(...s.screen);
  },
};

function draw(s, c) {
  const lines = [[4, 4, s.alarm ? 'FIRE' : 'Normal', 2]];
  if (s.alarm) lines.push([4, 28, [s.flame && 'Flame', s.smoke && 'Smoke', s.heat && 'Heat'].filter(Boolean).join(' ')]);
  else if (s.uptime < WARMUP_MS) lines.push([4, 28, `Smoke ready in ${Math.floor((WARMUP_MS - s.uptime) / 1000)}s`]);
  lines.push([4, 42, Number.isNaN(s.temperature) ? 'Heat sensor missing' : `${s.temperature.toFixed(1)} C  46% RH`]);
  lines.push([4, 54, c.smoke < SMOKE_MISSING ? 'Smoke sensor missing' : `Smoke ${c.smoke} mV`]);
  return [lines, s.alarm];
}
