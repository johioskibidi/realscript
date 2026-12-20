// Small QEMU helper for testing RealOS (monitor over TCP, plus QMP for mouse input).
import { spawn } from 'child_process';
import net from 'net';
import fs from 'fs';

export class Qemu {
  constructor(opts = {}) {
    this.iso = opts.iso !== undefined ? opts.iso : 'build/os/RealOS.iso';
    this.disk = opts.disk || null;
    this.extra = opts.extra || null;
    this.port = opts.port || 55555;
    this.qport = this.port + 1;
    this.serial = opts.serial || 'build/os/serial.log';
    this.mem = opts.mem || 128;
    this.sock = null;
    this.qsock = null;
    this.proc = null;
    this.buf = '';
    this.qbuf = '';
    this.qid = 1;
    this.qwait = new Map();
    this.pending = null;
  }
  start() {
    return new Promise((resolve, reject) => {
      try { fs.unlinkSync(this.serial); } catch (e) {}
      try { fs.unlinkSync('build/os/audio.wav'); } catch (e) {}
      const args = ['-m', String(this.mem), '-display', 'none', '-vga', 'std',
        '-audiodev', 'wav,id=snd0,path=build/os/audio.wav', '-device', 'AC97,audiodev=snd0',
        '-device', 'piix3-usb-uhci,id=usb1',
        '-serial', 'file:' + this.serial,
        '-monitor', 'tcp:127.0.0.1:' + this.port + ',server,nowait',
        '-qmp', 'tcp:127.0.0.1:' + this.qport + ',server,nowait',
        '-no-reboot', '-rtc', 'base=localtime'];
      if (process.env.QTRACE) args.push('-trace', process.env.QTRACE, '-D', 'build/os/qtrace.log');
      if (process.env.QDEBUG) args.push('-d', process.env.QDEBUG, '-D', 'build/os/qdebug.log');
      if (this.extra) args.push(...this.extra);
      if (this.disk) args.push('-drive', 'file=' + this.disk + ',format=raw,if=ide,index=0,media=disk');
      if (this.iso) args.push('-cdrom', this.iso, '-boot', 'd');
      else args.push('-boot', 'c');
      this.err = ''; this.proc = spawn('qemu-system-x86_64', args, { stdio: ['ignore', 'ignore', 'pipe'] });
      this.proc.stderr.on('data', d => { this.err += d.toString(); });
      this.proc.on('exit', (code, sig) => { this.exited = code + '/' + sig; });
      this.proc.on('error', reject);
      const tryConnect = (n) => {
        const s = net.connect(this.port, '127.0.0.1');
        let done = false;
        s.on('connect', () => { this.sock = s; if (done) return; done = true; resolve(); });
        s.on('error', () => { if (done) return; if (n > 60) { done = true; reject(new Error('monitor connect failed')); } else setTimeout(() => tryConnect(n + 1), 100); });
        s.on('data', (d) => this._data(d.toString()));
      };
      tryConnect(0);
      const tryQmp = (n) => {
        const s = net.connect(this.qport, '127.0.0.1');
        s.on('connect', () => {
          this.qsock = s;
          s.write(JSON.stringify({ execute: 'qmp_capabilities' }) + '\n');
        });
        s.on('error', () => { if (n < 60) setTimeout(() => tryQmp(n + 1), 100); });
        s.on('data', (d) => this._qdata(d.toString()));
      };
      tryQmp(0);
    });
  }
  _data(s) {
    this.buf += s;
    if (this.pending && this.buf.includes('(qemu) ')) {
      const p = this.pending; this.pending = null;
      const out = this.buf; this.buf = '';
      p(out);
    }
  }
  _qdata(s) {
    this.qbuf += s;
    let nl;
    while ((nl = this.qbuf.indexOf('\n')) >= 0) {
      const line = this.qbuf.slice(0, nl);
      this.qbuf = this.qbuf.slice(nl + 1);
      let obj;
      try { obj = JSON.parse(line); } catch (e) { continue; }
      if (obj.id !== undefined && this.qwait.has(obj.id)) {
        const r = this.qwait.get(obj.id); this.qwait.delete(obj.id); r(obj);
      }
    }
  }
  qmp(execute, args) {
    return new Promise((resolve) => {
      if (!this.qsock) return resolve({ error: 'no qmp' });
      const id = this.qid++;
      this.qwait.set(id, resolve);
      this.qsock.write(JSON.stringify({ execute, arguments: args || {}, id }) + '\n');
      setTimeout(() => { if (this.qwait.has(id)) { this.qwait.delete(id); resolve({ timeout: true }); } }, 1500);
    });
  }
  hmp(cmd) {
    return new Promise((resolve) => {
      this.buf = '';
      this.pending = resolve;
      this.sock.write(cmd + '\n');
      setTimeout(() => { if (this.pending) { const p = this.pending; this.pending = null; p(this.buf); } }, 1500);
    });
  }
  async sendkey(key, holdMs = 30) { await this.hmp('sendkey ' + key + ' ' + holdMs); }
  async type(text) {
    const map = { ' ': 'spc', '\n': 'ret', '-': 'minus', '.': 'dot', '/': 'slash', '_': 'shift-minus', ':': 'shift-semicolon', '>': 'shift-dot', '<': 'shift-comma', ',': 'comma', '=': 'equal', ';': 'semicolon', '"': 'shift-apostrophe', "'": 'apostrophe', '!': 'shift-1', '?': 'shift-slash', '(': 'shift-9', ')': 'shift-0', '+': 'shift-equal', '|': 'shift-backslash', '*': 'shift-8', '#': 'shift-3', '@': 'shift-2' };
    for (const ch of text) {
      let k;
      if (ch >= 'A' && ch <= 'Z') k = 'shift-' + ch.toLowerCase();
      else if (map[ch]) k = map[ch];
      else k = ch;
      await this.sendkey(k, 20);
      await new Promise(r => setTimeout(r, 45));
    }
  }
  // Move the guest pointer by (dx, dy) in screen pixels (positive dy = down).
  async moveMouse(dx, dy) {
    let x = Math.round(dx), y = Math.round(dy);
    while (x !== 0 || y !== 0) {
      const sx = Math.max(-60, Math.min(60, x));
      const sy = Math.max(-60, Math.min(60, y));
      const ev = [];
      if (sx) ev.push({ type: 'rel', data: { axis: 'x', value: sx } });
      if (sy) ev.push({ type: 'rel', data: { axis: 'y', value: sy } });
      await this.qmp('input-send-event', { events: ev });
      x -= sx; y -= sy;
      await new Promise(r => setTimeout(r, 15));
    }
  }
  async mouseButton(b) {
    await this.qmp('input-send-event', { events: [{ type: 'btn', data: { down: !!b, button: 'left' } }] });
  }
  async screenshot(name) {
    const file = 'build/os/' + name + '.ppm';
    try { fs.unlinkSync(file); } catch (e) {}
    await this.hmp('screendump ' + process.cwd().replace(/\\/g, '/') + '/' + file);
    await new Promise(r => setTimeout(r, 250));
    return file;
  }
  async quit() {
    try { await this.hmp('quit'); } catch (e) {}
    if (this.proc) { try { this.proc.kill(); } catch (e) {} }
  }
  serialText() { try { return fs.readFileSync(this.serial, 'latin1'); } catch (e) { return ''; } }
}
