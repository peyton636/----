const http = require('http');
const https = require('https');
const fs = require('fs');
const path = require('path');

const PORT = 80;

// ==================== API Keys 配置 ====================
// 获取方式：
// OPENAI_KEY: https://platform.openai.com/account/api-keys (需绑卡，有$5试用额度)
// DASHSCOPE_KEY: https://dashscope.console.aliyun.com/apiKey (阿里云通义千问，每月免费额度)
// DOUBAO_KEY: https://console.volcengine.com/ark (字节豆包，体验阶段免费)
const OPENAI_KEY = process.env.OPENAI_KEY || 'sk-xxx';  // 改成你的真实 key
const DASHSCOPE_KEY = process.env.DASHSCOPE_KEY || 'sk-your-dashscope-api-key';  // 改成你的真实 key
const DOUBAO_KEY = process.env.DOUBAO_KEY || 'ark-your-doubao-api-key';  // 改成你的真实 key

// 天气 API 配置（wttr.in 免费无需 key；如需和风天气可在下方补充 KEY）
const WEATHER_API = 'wttr'; // 'wttr' 或 'qweather'
const QWEATHER_KEY = ''; // 和风天气 key（可选，留空用 wttr.in）

// ==================== 存储路径 ====================
const DATA_DIR = path.join(__dirname, 'data');
if (!fs.existsSync(DATA_DIR)) fs.mkdirSync(DATA_DIR);

const FILES = {
  todos:    path.join(DATA_DIR, 'todos.json'),
  status:   path.join(DATA_DIR, 'status.json'),
  timer:    path.join(DATA_DIR, 'timer.json'),      // 计时器配置+历史
  novel:    path.join(DATA_DIR, 'novel.json'),      // 小说数据
  novelCfg: path.join(DATA_DIR, 'novel_config.json'),
  comic:    path.join(DATA_DIR, 'comic.json'),
  word:     path.join(DATA_DIR, 'word.json'),       // 词库+背诵配置
  calendar: path.join(DATA_DIR, 'calendar.json'),   // 日历配置+事件
  weather:  path.join(DATA_DIR, 'weather.json'),
  ai:       path.join(DATA_DIR, 'ai.json'),         // AI 配置+对话记录
  quote:    path.join(DATA_DIR, 'quote.json'),      // 随机句子配置
  device:   path.join(DATA_DIR, 'device.json'),     // 设备配置(待机等)
};

// ==================== 默认值 ====================
const DEFAULTS = {
  todos:    { date: '', todos: [], version: 0 },
  status:   { online: false, lastUpdate: '', battery: null, ip: '' },
  timer:    { mode: 'count_up', target_sec: 0, records: [], pending_cmd: null, version: 0 },
  novel:    { title: '', chapters: [], version: 0 },
  novelCfg: { font_size: 18, page_mode: 'manual', interval: 15, pending_cmd: null, version: 0 },
  comic:    { title: '', pages: [], page_mode: 'manual', pending_cmd: null, version: 0 },
  word:     { book: 'cet4', custom_words: [], per_day: 20, pending_cmd: null, version: 0 },
  calendar: { lunar: true, holiday: true, workday: true, events: [], version: 0 },
  weather:  { city: '', temp: '', text: '', forecast: '', version: 0 },
  ai:       { voice: false, auto_talk: false, model: 'default', messages: [], pending_reply: null, version: 0 },
  quote:    { kind: 'word', interval: 30, pending_cmd: null, version: 0 },
  device:   { standby: false, timeout: 10, pending_cmd: null, version: 0 },
};

// ==================== 文件读写 ====================
function readFile(filePath, defaultValue) {
  try {
    const data = fs.readFileSync(filePath, 'utf8');
    return JSON.parse(data);
  } catch {
    fs.writeFileSync(filePath, JSON.stringify(defaultValue, null, 2));
    return JSON.parse(JSON.stringify(defaultValue));
  }
}
function writeFile(filePath, data) {
  fs.writeFileSync(filePath, JSON.stringify(data, null, 2));
}
function bumpVersion(obj) { obj.version = (obj.version || 0) + 1; obj.updateTime = new Date().toISOString(); }

const MIME = {
  '.html': 'text/html; charset=utf-8',
  '.css': 'text/css',
  '.js': 'application/javascript',
  '.json': 'application/json',
  '.png': 'image/png',
  '.jpg': 'image/jpeg',
  '.ico': 'image/x-icon',
};

function serveStatic(req, res) {
  let filePath = req.url === '/' ? '/epaper_todo_upload.html' : req.url;
  filePath = path.join(__dirname, filePath);
  const ext = path.extname(filePath);
  const contentType = MIME[ext] || 'application/octet-stream';
  fs.readFile(filePath, (err, data) => {
    if (err) { res.writeHead(404, { 'Content-Type': 'text/plain' }); res.end('Not Found'); return; }
    res.writeHead(200, { 'Content-Type': contentType }); res.end(data);
  });
}

// ==================== HTTP 辅助 ====================
function readBody(req) {
  return new Promise((resolve, reject) => {
    let body = '';
    req.on('data', c => body += c);
    req.on('end', () => { try { resolve(JSON.parse(body || '{}')); } catch (e) { reject(e); } });
    req.on('error', reject);
  });
}
function jsonOk(res, obj) { res.writeHead(200, { 'Content-Type': 'application/json' }); res.end(JSON.stringify(obj)); }
function jsonErr(res, code, msg) { res.writeHead(code, { 'Content-Type': 'application/json' }); res.end(JSON.stringify({ ok: false, error: msg })); }

// ==================== type 处理器注册表 ====================
// 每个 handler: { onUpload(data, req, res), onQuery(params, req, res) }
// onUpload 返回要回给网页的内容；同时写入文件供 ESP32 轮询
const handlers = {};

function register(type, handler) { handlers[type] = handler; }

function callUpload(type, data, req, res) {
  const h = handlers[type];
  if (!h || !h.onUpload) return jsonErr(res, 400, '不支持的 type(上传): ' + type);
  Promise.resolve(h.onUpload(data, req)).then(r => jsonOk(res, { ok: true, version: r && r.version, ...r })).catch(e => jsonErr(res, 500, e.message));
}
function callQuery(type, params, req, res) {
  const h = handlers[type];
  if (!h || !h.onQuery) return jsonErr(res, 400, '不支持的 type(查询): ' + type);
  Promise.resolve(h.onQuery(params, req)).then(r => jsonOk(res, r)).catch(e => jsonErr(res, 500, e.message));
}

// ==================== 各 type 处理器 ====================

// ---- todo ----
register('todo', {
  onUpload(data) {
    const o = readFile(FILES.todos, DEFAULTS.todos);
    o.date = data.date; o.todos = data.todos; bumpVersion(o);
    writeFile(FILES.todos, o); console.log(`[todo] v${o.version} date=${o.date}`);
    return { version: o.version };
  },
});

// ---- timer_config ----
register('timer_config', {
  onUpload(data) {
    const o = readFile(FILES.timer, DEFAULTS.timer);
    if (data.mode !== undefined) o.mode = data.mode;
    if (data.target_sec !== undefined) o.target_sec = data.target_sec;
    bumpVersion(o); writeFile(FILES.timer, o);
    console.log(`[timer_config] mode=${o.mode} target=${o.target_sec}`);
    return { version: o.version };
  },
});

// ---- timer_record ----
register('timer_record', {
  onUpload(data) {
    const o = readFile(FILES.timer, DEFAULTS.timer);
    if (data.cmd === 'start') {
      o.current = { start: new Date().toISOString(), label: data.label || '' };
      o.pending_cmd = 'start';
    } else if (data.cmd === 'stop') {
      if (o.current) {
        const end = new Date().toISOString();
        o.records.unshift({ start: o.current.start, end, duration: data.duration || '', label: o.current.label });
        if (o.records.length > 100) o.records = o.records.slice(0, 100);
        o.current = null;
      }
      o.pending_cmd = 'stop';
    } else if (data.cmd === 'pause') {
      o.pending_cmd = 'pause';
    } else if (data.cmd === 'history') {
      // 主动推送历史记录到设备
      o.pending_cmd = 'history';
    }
    bumpVersion(o); writeFile(FILES.timer, o);
    console.log(`[timer_record] cmd=${data.cmd}`);
    return { version: o.version };
  },
});

// ---- timer_history_req (查询) ----
register('timer_history_req', {
  onQuery(params) {
    const o = readFile(FILES.timer, DEFAULTS.timer);
    const limit = parseInt(params.limit) || 20;
    return { records: o.records.slice(0, limit) };
  },
});

// ---- novel ----
register('novel', {
  onUpload(data) {
    const o = readFile(FILES.novel, DEFAULTS.novel);
    o.title = data.title || o.title;
    if (data.chapters && data.chapters.length) {
      o.chapters = data.chapters; // 覆盖式（一次一章）
    }
    bumpVersion(o); writeFile(FILES.novel, o);
    // 同时更新阅读配置
    const cfg = readFile(FILES.novelCfg, DEFAULTS.novelCfg);
    if (data.font_size) cfg.font_size = data.font_size;
    if (data.page_mode) cfg.page_mode = data.page_mode;
    if (data.interval) cfg.interval = data.interval;
    bumpVersion(cfg); writeFile(FILES.novelCfg, cfg);
    console.log(`[novel] v${o.version} title=${o.title} chapters=${o.chapters.length}`);
    return { version: o.version };
  },
});

// ---- novel_config ----
register('novel_config', {
  onUpload(data) {
    const o = readFile(FILES.novelCfg, DEFAULTS.novelCfg);
    if (data.font_size) o.font_size = data.font_size;
    if (data.page_mode) o.page_mode = data.page_mode;
    if (data.interval) o.interval = data.interval;
    if (data.cmd) o.pending_cmd = data.cmd; // prev/next/toc
    if (data.kind === 'comic') { // 漫画复用此通道
      const c = readFile(FILES.comic, DEFAULTS.comic);
      c.pending_cmd = data.cmd; bumpVersion(c); writeFile(FILES.comic, c);
    }
    bumpVersion(o); writeFile(FILES.novelCfg, o);
    console.log(`[novel_config] cmd=${data.cmd||'-'} font=${o.font_size}`);
    return { version: o.version };
  },
});

// ---- comic ----
register('comic', {
  onUpload(data) {
    const o = readFile(FILES.comic, DEFAULTS.comic);
    o.title = data.title || o.title;
    if (data.pages) o.pages = data.pages;
    if (data.page_mode) o.page_mode = data.page_mode;
    bumpVersion(o); writeFile(FILES.comic, o);
    console.log(`[comic] v${o.version} title=${o.title} pages=${o.pages.length}`);
    return { version: o.version };
  },
});

// ---- wordbook (自定义词库) ----
register('wordbook', {
  onUpload(data) {
    const o = readFile(FILES.word, DEFAULTS.word);
    o.custom_words = data.words || [];
    o.book = 'custom';
    bumpVersion(o); writeFile(FILES.word, o);
    console.log(`[wordbook] 自定义词库 ${o.custom_words.length} 词`);
    return { version: o.version };
  },
});

// ---- wordbook_builtin ----
register('wordbook_builtin', {
  onUpload(data) {
    const o = readFile(FILES.word, DEFAULTS.word);
    o.book = data.book || 'cet4';
    bumpVersion(o); writeFile(FILES.word, o);
    console.log(`[wordbook_builtin] book=${o.book}`);
    return { version: o.version };
  },
});

// ---- word_recite_config ----
register('word_recite_config', {
  onUpload(data) {
    const o = readFile(FILES.word, DEFAULTS.word);
    if (data.per_day) o.per_day = data.per_day;
    if (data.book) o.book = data.book;
    if (data.cmd) o.pending_cmd = data.cmd; // prev/next/show
    bumpVersion(o); writeFile(FILES.word, o);
    console.log(`[word_recite_config] per_day=${o.per_day} cmd=${data.cmd||'-'}`);
    return { version: o.version };
  },
});

// ---- calendar_event ----
register('calendar_event', {
  onUpload(data) {
    const o = readFile(FILES.calendar, DEFAULTS.calendar);
    if (data.date && data.title) {
      o.events.push({ date: data.date, kind: data.kind || 'important', title: data.title });
      bumpVersion(o); writeFile(FILES.calendar, o);
      console.log(`[calendar_event] ${data.date} ${data.title}`);
    }
    return { version: o.version };
  },
  onQuery(params) {
    const o = readFile(FILES.calendar, DEFAULTS.calendar);
    const limit = parseInt(params.limit) || 50;
    return { events: o.events.slice(-limit) };
  },
});

// ---- calendar_config ----
register('calendar_config', {
  onUpload(data) {
    const o = readFile(FILES.calendar, DEFAULTS.calendar);
    if (data.lunar !== undefined) o.lunar = data.lunar;
    if (data.holiday !== undefined) o.holiday = data.holiday;
    if (data.workday !== undefined) o.workday = data.workday;
    bumpVersion(o); writeFile(FILES.calendar, o);
    console.log(`[calendar_config] lunar=${o.lunar} holiday=${o.holiday} workday=${o.workday}`);
    return { version: o.version };
  },
});

// ---- weather ----
register('weather', {
  onUpload(data) {
    const o = readFile(FILES.weather, DEFAULTS.weather);
    Object.assign(o, { city: data.city, temp: data.temp, text: data.text, forecast: data.forecast });
    bumpVersion(o); writeFile(FILES.weather, o);
    console.log(`[weather] ${o.city} ${o.temp}℃ ${o.text}`);
    return { version: o.version };
  },
});

// ==================== 天气 API 抓取 ====================
// 英文天气描述 → 中文
const WEATHER_DESC_MAP = {
  'sunny':'晴','clear':'晴','partly cloudy':'多云','cloudy':'阴','overcast':'阴',
  'mist':'薄雾','fog':'雾','patchy rain possible':'可能小雨','patchy rain nearby':'可能小雨',
  'light rain':'小雨','light drizzle':'小雨','moderate rain':'中雨','heavy rain':'大雨',
  'light snow':'小雪','moderate snow':'中雪','heavy snow':'大雪','thundery outbreak possible':'可能雷阵雨',
  'thunder':'雷阵雨','patchy light snow':'小雪','blizzard':'暴风雪',
};

function httpsGet(url) {
  return new Promise((resolve, reject) => {
    https.get(url, { headers: { 'User-Agent': 'curl/7.0' } }, (resp) => {
      const chunks = [];
      resp.on('data', c => chunks.push(c));
      resp.on('end', () => {
        const buffer = Buffer.concat(chunks);
        const encoding = resp.headers['content-type']?.includes('charset=')
          ? resp.headers['content-type'].match(/charset=([^;]+)/)?.[1] || 'utf8'
          : 'utf8';
        try {
          const text = buffer.toString(encoding);
          resolve(text);
        } catch (e) {
          // 如果指定编码失败，尝试 utf8 和 gbk
          try { resolve(buffer.toString('utf8')); }
          catch (e2) {
            try { resolve(buffer.toString('gbk')); }
            catch (e3) { resolve(buffer.toString('hex')); }
          }
        }
      });
    }).on('error', reject);
  });
}

async function fetchWeatherWttr(city) {
  // wttr.in 支持：拼音/英文城市名，返回 JSON
  const url = `https://wttr.in/${encodeURIComponent(city)}?format=j1&lang=zh`;
  const raw = await httpsGet(url);
  try {
    // 尝试直接解析
    const j = JSON.parse(raw);
    const cur = j.current_condition[0];
    const descEn = (cur.weatherDesc[0].value || '').toLowerCase();
    const text = WEATHER_DESC_MAP[descEn] || cur.weatherDesc[0].value || '';
    const temp = cur.temp_C;
    // 未来3天预报
    const forecast = (j.weather || []).slice(0, 3).map(d => {
      const dd = new Date(d.date);
      const wday = ['周日','周一','周二','周三','周四','周五','周六'][dd.getDay()];
      const dDesc = (d.hourly[4] && d.hourly[4].weatherDesc[0].value) || '';
      return `${wday} ${WEATHER_DESC_MAP[dDesc.toLowerCase()] || dDesc} ${d.mintempC}~${d.maxtempC}℃`;
    }).join('\n');
    return { city, temp, text, forecast };
  } catch (e) {
    console.error('[fetchWeatherWttr] JSON解析失败:', e);
    // 如果解析失败，返回默认值
    return { 
      city, 
      temp: '--', 
      text: '天气数据获取失败', 
      forecast: '' 
    };
  }
}

async function fetchWeatherQweather(city) {
  // 和风天气：先查城市 ID（location 查询），再查天气
  const locUrl = `https://geoapi.qweather.com/v2/city/lookup?location=${encodeURIComponent(city)}&key=${QWEATHER_KEY}`;
  const locRaw = await httpsGet(locUrl);
  const loc = JSON.parse(locRaw);
  if (!loc.location || !loc.location.length) throw new Error('城市未找到');
  const cityId = loc.location[0].id;
  const wUrl = `https://devapi.qweather.com/v7/weather/3d?location=${cityId}&key=${QWEATHER_KEY}`;
  const wRaw = await httpsGet(wUrl);
  const w = JSON.parse(wRaw);
  const cur = w.daily[0];
  const text = cur.textDay;
  const temp = cur.tempMax;
  const forecast = w.daily.map(d => `${d.fxDate} ${d.textDay} ${d.tempMin}~${d.tempMax}℃`).join('\n');
  return { city, temp, text, forecast };
}

async function fetchWeather(city) {
  if (WEATHER_API === 'qweather' && QWEATHER_KEY) {
    return fetchWeatherQweather(city);
  }
  return fetchWeatherWttr(city);
}

// AI API 调用函数（接收用户配置的参数）
async function callAIAPI(apiUrl, userInput, modelId, apiKey) {
  console.log(`[callAIAPI] URL=${apiUrl} Model=${modelId}`);
  
  if (apiUrl.includes('dashscope.aliyuncs.com')) {
    // 通义千问 API
    const postData = JSON.stringify({
      model: modelId,
      input: { messages: [{ role: 'user', content: userInput }] },
      parameters: { temperature: 0.7 }
    });
    
    const options = {
      hostname: 'dashscope.aliyuncs.com',
      path: '/api/v1/services/aigc/text-generation/generation',
      method: 'POST',
      headers: {
        'Authorization': `Bearer ${apiKey}`,
        'Content-Type': 'application/json',
        'Content-Length': Buffer.byteLength(postData)
      }
    };
    
    return await httpsRequest(options, postData);
  } else if (apiUrl.includes('volcengine.com') || apiUrl.includes('ark.cn-beijing')) {
    // 豆包 API（字节）
    const postData = JSON.stringify({
      model: modelId,
      messages: [{ role: 'user', content: userInput }],
      temperature: 0.7,
      max_tokens: 500
    });
    
    const options = {
      hostname: 'ark.cn-beijing.volces.com',
      path: '/api/v1/chat/completions',
      method: 'POST',
      headers: {
        'Authorization': `Bearer ${apiKey}`,
        'Content-Type': 'application/json',
        'Content-Length': Buffer.byteLength(postData)
      }
    };
    
    return await httpsRequest(options, postData);
  } else if (apiUrl.includes('openai.com')) {
    // OpenAI 兼容接口
    const postData = JSON.stringify({
      model: modelId,
      messages: [{ role: 'user', content: userInput }],
      temperature: 0.7,
      max_tokens: 500
    });
    
    const options = {
      hostname: 'api.openai.com',
      path: '/v1/chat/completions',
      method: 'POST',
      headers: {
        'Authorization': `Bearer ${apiKey}`,
        'Content-Type': 'application/json',
        'Content-Length': Buffer.byteLength(postData)
      }
    };
    
    return await httpsRequest(options, postData);
  } else {
    throw new Error('不支持的 API 地址：' + apiUrl);
  }
}

// HTTPS 请求封装
async function httpsRequest(options, postData) {
  return new Promise((resolve, reject) => {
    const timeout = setTimeout(() => {
      req.destroy();
      reject(new Error('API 请求超时（30秒）'));
    }, 30000);
    
    const req = https.request(options, (res) => {
      let data = '';
      res.on('data', chunk => data += chunk);
      res.on('end', () => {
        clearTimeout(timeout);
        try {
          console.log('[httpsRequest] 原始响应:', data.substring(0, 200));
          const response = JSON.parse(data);
          
          // OpenAI 兼容格式
          if (response.choices && response.choices[0]) {
            const content = response.choices[0].message?.content || response.choices[0].text;
            if (content) resolve(content);
            else throw new Error('choices[0] 无 content/text');
          }
          // 通义千问格式
          else if (response.output && response.output.text) {
            resolve(response.output.text);
          }
          // 豆包格式
          else if (response.data && response.data[0] && response.data[0].content) {
            resolve(response.data[0].content);
          }
          else {
            throw new Error('API 返回格式异常: ' + JSON.stringify(response).substring(0, 100));
          }
        } catch (e) {
          clearTimeout(timeout);
          console.error('[httpsRequest] 解析失败:', e.message, '响应:', data.substring(0, 300));
          reject(new Error('API 响应解析失败: ' + e.message));
        }
      });
    });
    
    req.on('error', (e) => {
      clearTimeout(timeout);
      console.error('[httpsRequest] 请求错误:', e.message);
      reject(new Error('API 请求失败: ' + e.message));
    });
    
    req.setTimeout(30000, () => {
      req.destroy();
      reject(new Error('API 请求超时'));
    });
    
    req.write(postData);
    req.end();
  });
}

// AI 模型配置
const AI_MODELS = {
  'default': { name: '默认回复', api: null },
  'gpt': { name: 'GPT-4', api: 'https://api.openai.com/v1/chat/completions' },
  'qwen': { name: '通义千问', api: 'https://dashscope.aliyuncs.com/api/v1/services/aigc/text-generation/generation' },
  'doubao': { name: '豆包', api: 'https://ark.cn-beijing.volces.com/api/v1/chat/completions' },
};

// ---- ai_chat ----
register('ai_chat', {
  async onUpload(data) {
    console.log('[ai_chat] 收到请求:', JSON.stringify(data).substring(0, 100));
    const o = readFile(FILES.ai, DEFAULTS.ai);
    if (data.role && data.text) {
      o.messages.push({ role: data.role, text: data.text, time: new Date().toISOString() });
      if (o.messages.length > 200) o.messages = o.messages.slice(-200);
      
      // 调用大模型 API
      try {
        // 优先使用网页传来的配置，否则用服务器的硬编码配置
        const apiUrl = data.api_url || (o.model === 'qwen' ? 'https://dashscope.aliyuncs.com/api/v1/services/aigc/text-generation/generation' : 
                                        o.model === 'doubao' ? 'https://ark.cn-beijing.volces.com/api/v1/chat/completions' :
                                        'https://api.openai.com/v1/chat/completions');
        const modelId = data.model_id || (o.model === 'qwen' ? 'qwen-turbo' : o.model === 'doubao' ? 'doubao-pro' : 'gpt-3.5-turbo');
        const apiKey = data.api_key || (o.model === 'qwen' ? DASHSCOPE_KEY : o.model === 'doubao' ? DOUBAO_KEY : OPENAI_KEY);
        
        console.log('[ai_chat] 使用配置 - URL:', apiUrl, 'Model:', modelId);
        
        if (!apiKey || apiKey === 'sk-xxx') {
          o.pending_reply = '❌ API Key 未配置或为空。请在网页上配置正确的 API Key 后再试。';
        } else {
          console.log('[ai_chat] 调用 API...');
          const reply = await callAIAPI(apiUrl, data.text, modelId, apiKey);
          o.pending_reply = reply;
          console.log('[ai_chat] API 返回:', reply.substring(0, 50));
        }
      } catch (error) {
        console.error('[ai_chat] API 调用失败:', error.message);
        o.pending_reply = `❌ AI 调用失败：${error.message}`;
      }
    }
    bumpVersion(o); writeFile(FILES.ai, o);
    console.log(`[ai_chat] 回复:`, o.pending_reply.substring(0, 50));
    return { version: o.version, reply: o.pending_reply };
  },
});

// ---- ai_config ----
register('ai_config', {
  onUpload(data) {
    const o = readFile(FILES.ai, DEFAULTS.ai);
    if (data.voice !== undefined) o.voice = data.voice;
    if (data.auto_talk !== undefined) o.auto_talk = data.auto_talk;
    if (data.model) o.model = data.model;
    bumpVersion(o); writeFile(FILES.ai, o);
    console.log(`[ai_config] model=${o.model} voice=${o.voice}`);
    return { version: o.version };
  },
});

// ---- quote_config ----
register('quote_config', {
  onUpload(data) {
    const o = readFile(FILES.quote, DEFAULTS.quote);
    if (data.kind) o.kind = data.kind;
    if (data.interval) o.interval = data.interval;
    if (data.cmd) o.pending_cmd = data.cmd; // next/pause
    bumpVersion(o); writeFile(FILES.quote, o);
    console.log(`[quote_config] kind=${o.kind} cmd=${data.cmd||'-'}`);
    return { version: o.version };
  },
});

// ---- standby_config ----
register('standby_config', {
  onUpload(data) {
    const o = readFile(FILES.device, DEFAULTS.device);
    if (data.standby !== undefined) o.standby = data.standby;
    if (data.timeout) o.timeout = data.timeout;
    bumpVersion(o); writeFile(FILES.device, o);
    console.log(`[standby_config] standby=${o.standby} timeout=${o.timeout}`);
    return { version: o.version };
  },
});

// ---- device_config ----
register('device_config', {
  onUpload(data) {
    const o = readFile(FILES.device, DEFAULTS.device);
    o.pending_cmd = data.action; // refresh/clear/reboot/sleep
    bumpVersion(o); writeFile(FILES.device, o);
    console.log(`[device_config] action=${data.action}`);
    return { version: o.version };
  },
});

// ==================== HTTP 服务器 ====================
const server = http.createServer(async (req, res) => {
  res.setHeader('Access-Control-Allow-Origin', '*');
  res.setHeader('Access-Control-Allow-Methods', 'GET, POST, OPTIONS');
  res.setHeader('Access-Control-Allow-Headers', 'Content-Type');
  if (req.method === 'OPTIONS') { res.writeHead(204); res.end(); return; }

  // 分离 URL（去掉 query）
  const url = req.url.split('?')[0];
  const params = {};
  if (req.url.includes('?')) {
    new URLSearchParams(req.url.split('?')[1]).forEach((v, k) => params[k] = v);
  }

  try {
    // ========== POST /api/upload - 网页按 type 上传/控制 ==========
    if (req.method === 'POST' && url === '/api/upload') {
      const payload = await readBody(req);
      if (!payload.type) return jsonErr(res, 400, '缺少 type 字段');
      return callUpload(payload.type, payload.data || {}, req, res);
    }

    // ========== GET /api/query - 网页按 type 查询 ==========
    if (req.method === 'GET' && url === '/api/query') {
      const type = params.type;
      if (!type) return jsonErr(res, 400, '缺少 type 参数');
      return callQuery(type, params, req, res);
    }

    // ========== POST /api/esp32/status - ESP32 上报状态 ==========
    if (req.method === 'POST' && url === '/api/esp32/status') {
      const payload = await readBody(req);
      const status = readFile(FILES.status, DEFAULTS.status);
      status.online = true;
      status.lastUpdate = new Date().toISOString();
      status.battery = payload.battery !== undefined ? payload.battery : status.battery;
      status.ip = req.socket.remoteAddress;
      Object.keys(payload).forEach(k => { if (k !== 'battery') status[k] = payload[k]; });
      writeFile(FILES.status, status);
      return jsonOk(res, { ok: true });
    }

    // ========== GET /api/esp32/poll - ESP32 轮询所有待执行数据 ==========
    // ESP32 拉取所有 type 的最新数据，用于本地刷新
    if (req.method === 'GET' && url === '/api/esp32/poll') {
      const result = {};
      const v = params.version ? JSON.parse(params.version) : {};
      // 返回有变化的数据
      ['todos', 'timer', 'novel', 'novelCfg', 'comic', 'word', 'calendar', 'weather', 'ai', 'quote', 'device'].forEach(key => {
        const o = readFile(FILES[key], DEFAULTS[key]);
        if (v[key] === undefined || (o.version || 0) > v[key]) {
          result[key] = o;
        }
      });
      return jsonOk(res, result);
    }

    // ========== GET /api/esp32/ack - ESP32 确认已处理某 type 的 pending_cmd ==========
    if (req.method === 'GET' && url === '/api/esp32/ack') {
      const key = params.key; // timer/novelCfg/comic/word/quote/device/ai
      const cmdField = params.field || 'pending_cmd';
      if (key && FILES[key]) {
        const o = readFile(FILES[key], DEFAULTS[key]);
        if (o[cmdField] !== undefined) { o[cmdField] = null; writeFile(FILES[key], o); }
      }
      return jsonOk(res, { ok: true });
    }

    // ========== 兼容旧接口 ==========
    // POST /api/todos (旧网页上传待办)
    if (req.method === 'POST' && url === '/api/todos') {
      const payload = await readBody(req);
      return callUpload('todo', payload, req, res);
    }
    // GET /api/todos (ESP32 轮询待办)
    if (req.method === 'GET' && url === '/api/todos') {
      const o = readFile(FILES.todos, DEFAULTS.todos);
      return jsonOk(res, o);
    }
    // POST /api/upload 兼容 ESP32 旧状态上报（无 type 字段时当状态处理）
    if (req.method === 'POST' && url === '/api/esp32/upload') {
      const payload = await readBody(req);
      const status = readFile(FILES.status, DEFAULTS.status);
      status.online = true; status.lastUpdate = new Date().toISOString();
      status.battery = payload.battery !== undefined ? payload.battery : status.battery;
      status.ip = req.socket.remoteAddress;
      Object.keys(payload).forEach(k => { if (k !== 'battery') status[k] = payload[k]; });
      writeFile(FILES.status, status);
      return jsonOk(res, { ok: true });
    }
    // GET /api/status (网页查 ESP32 状态)
    if (req.method === 'GET' && url === '/api/status') {
      const status = readFile(FILES.status, DEFAULTS.status);
      if (status.lastUpdate) {
        if (new Date() - new Date(status.lastUpdate) > 5 * 60 * 1000) status.online = false;
      }
      return jsonOk(res, status);
    }

    // ========== GET /api/weather/fetch - 网页触发服务器抓取天气 API ==========
    if (req.method === 'GET' && url === '/api/weather/fetch') {
      const city = params.city;
      if (!city) return jsonErr(res, 400, '缺少 city 参数');
      try {
        const w = await fetchWeather(city);
        // 存入 weather.json 供 ESP32 轮询
        const o = readFile(FILES.weather, DEFAULTS.weather);
        Object.assign(o, w); bumpVersion(o); writeFile(FILES.weather, o);
        console.log(`[weather/fetch] ${w.city} ${w.temp}℃ ${w.text}`);
        return jsonOk(res, { ok: true, ...w, version: o.version });
      } catch (e) {
        console.error('[weather/fetch] 失败:', e.message);
        return jsonErr(res, 502, '天气 API 调用失败: ' + e.message);
      }
    }

    // 静态文件
    serveStatic(req, res);
  } catch (e) {
    console.error('服务器错误:', e);
    jsonErr(res, 500, e.message);
  }
});

server.listen(PORT, '0.0.0.0', () => {
  console.log(`服务已启动: http://0.0.0.0:${PORT}`);
  console.log(`外部访问地址: http://47.97.5.78:${PORT}`);
  console.log('数据目录:', DATA_DIR);
  console.log('已注册 type:', Object.keys(handlers).join(', '));
});
