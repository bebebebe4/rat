// index.js — signaling + раздача html, Node 18+, npm i ws
const { WebSocketServer } = require('ws');
const http = require('http');
const fs = require('fs');
const path = require('path');

const PORT = process.env.PORT || 8080;

const staticServer = http.createServer((req, res) => {
  let f = req.url.split('?')[0];
  if (f === '/') f = '/client.html';
  const p = path.join(__dirname, f);
  if (!fs.existsSync(p)) { res.writeHead(404); return res.end('404'); }
  const type = p.endsWith('.html') ? 'text/html; charset=utf-8' : 'application/octet-stream';
  res.writeHead(200, { 'Content-Type': type });
  fs.createReadStream(p).pipe(res);
});
staticServer.listen(PORT, () => console.log('http://localhost:' + PORT));

const wss = new WebSocketServer({ server: staticServer });
const clients = new Map();

wss.on('connection', ws => {
  const id = Math.random().toString(36).slice(2, 10);
  ws.id = id; ws.role = null;
  clients.set(id, ws);

  ws.on('message', raw => {
    let m; try { m = JSON.parse(raw); } catch { return; }

    if (m.type === 'hello') {
      ws.role = m.role;
      ws.ua = m.ua || '';
      ws.host = m.host || '';
      ws.send(JSON.stringify({ type: 'id', id }));
      broadcastPanels();
      return;
    }
    if (m.type === 'list') { broadcastPanels(); return; }

    if (m.type === 'relay') {
      const t = clients.get(m.to);
      if (t && t.readyState === 1) t.send(JSON.stringify({ ...m.payload, from: id }));
      return;
    }

    // агент отвечает напрямую на свой id
    if (m.to) {
      const t = clients.get(m.to);
      if (t && t.readyState === 1) t.send(JSON.stringify(m));
    }
  });

  ws.on('close', () => { clients.delete(id); broadcastPanels(); });
});

function broadcastPanels() {
  const list = [...clients.values()]
    .filter(c => c.role === 'client')
    .map(c => ({ id: c.id, ua: c.ua, host: c.host }));
  for (const c of clients.values())
    if (c.role === 'panel') c.send(JSON.stringify({ type: 'clients', list }));
}

console.log('WS тоже на :' + PORT);
