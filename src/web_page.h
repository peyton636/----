#pragma once

// 嵌入的 HTML 页面（与 D:/浏览器/epaper_todo_upload.html 保持一致）
// POST 数据格式: {"date":"2026-07-21","todos":["事项1","事项2"]}
// POST 目标: /api/todos
const char HTML_PAGE[] PROGMEM = R"raw(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>今日待办 - 墨水屏控制器</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,"Helvetica Neue",Arial,sans-serif;background:#f4f4f5;color:#18181b;padding:2rem 1rem;max-width:520px;margin:0 auto}
h1{font-size:20px;font-weight:600;margin-bottom:.25rem;color:#09090b}
.sub{font-size:13px;color:#71717a;margin-bottom:1.5rem}
.card{background:#fff;border:1px solid #e4e4e7;border-radius:12px;padding:1.25rem;box-shadow:0 1px 3px rgba(0,0,0,.05)}
.label{font-size:12px;font-weight:500;color:#71717a;margin-bottom:6px;display:block}
.item-row{display:flex;gap:8px;margin-bottom:8px;align-items:center}
.item-row input{flex:1;height:38px;border:1px solid #e4e4e7;border-radius:6px;padding:0 10px;font-size:14px;background:#fafafa;color:#18181b;outline:none;transition:border-color .15s,background-color .15s}
.item-row input:focus{border-color:#18181b;background:#fff}
.item-row input::placeholder{color:#a1a1aa}
.del-btn{width:32px;height:32px;border:none;background:none;cursor:pointer;color:#a1a1aa;font-size:16px;border-radius:6px;display:flex;align-items:center;justify-content:center;flex-shrink:0;transition:background .15s,color .15s}
.del-btn:hover{background:#fee2e2;color:#ef4444}
.add-btn{width:100%;height:38px;border:1px dashed #d4d4d8;border-radius:6px;background:none;cursor:pointer;font-size:13px;color:#52525b;margin-top:4px;transition:background .15s,color .15s,border-color .15s}
.add-btn:hover{background:#f4f4f5;color:#18181b;border-color:#a1a1aa}
.divider{border:none;border-top:1px solid #f4f4f5;margin:1.25rem 0}
.date-row{display:flex;gap:8px;align-items:center;margin-bottom:1.25rem}
.date-row input[type=date]{flex:1;height:38px;border:1px solid #e4e4e7;border-radius:6px;padding:0 10px;font-size:13px;background:#fafafa;color:#18181b;outline:none}
.date-row input[type=date]:focus{border-color:#18181b;background:#fff}
.btn-today{height:38px;padding:0 14px;border:1px solid #e4e4e7;border-radius:6px;background:#fafafa;color:#3f3f46;font-size:13px;font-weight:500;cursor:pointer;transition:background .15s}
.btn-today:hover{background:#f4f4f5}
.send-btn{width:100%;height:42px;background:#18181b;color:#fff;border:none;border-radius:6px;font-size:14px;font-weight:500;cursor:pointer;margin-top:1.25rem;transition:background .15s,opacity .15s}
.send-btn:hover{background:#27272a}
.send-btn:disabled{opacity:.4;cursor:not-allowed}
.status{font-size:13px;text-align:center;margin-top:12px;min-height:18px;color:#71717a}
.status.ok{color:#16a34a;font-weight:500}
.status.err{color:#dc2626;font-weight:500}
.preview-card{background:#fafafa;border:1px solid #e4e4e7;border-radius:8px;padding:1rem;margin-top:1rem}
.preview-title{font-size:11px;color:#a1a1aa;margin-bottom:8px;letter-spacing:.05em;text-transform:uppercase;font-weight:600}
.preview-date{font-size:14px;font-weight:600;color:#18181b;margin-bottom:8px}
.preview-item{font-size:13px;color:#3f3f46;padding:3px 0;display:flex;gap:6px;align-items:flex-start}
.preview-item::before{content:"\2022";color:#a1a1aa;flex-shrink:0}
</style>
</head>
<body>
<h1>今日待办</h1>
<p class="sub">填写后发送到墨水屏显示</p>
<div class="card">
  <span class="label">日期</span>
  <div class="date-row">
    <input type="date" id="todo-date" onchange="updatePreview()">
    <button class="btn-today" onclick="setToday()">今天</button>
  </div>
  <span class="label">待办事项(最多5条)</span>
  <div id="items-wrap"></div>
  <button class="add-btn" onclick="addItem()" id="add-btn">+ 添加一条</button>
  <hr class="divider">
  <div class="preview-card" id="preview" style="display:none">
    <div class="preview-title">预览效果</div>
    <div class="preview-date" id="pv-date"></div>
    <div id="pv-items"></div>
  </div>
  <button class="send-btn" id="send-btn" onclick="sendToESP32()">发送到墨水屏</button>
  <div class="status" id="status"></div>
</div>
<script>
const MAX=5;let items=[];
function setToday(){const d=new Date();const localDate=new Date(d.getTime()-(d.getTimezoneOffset()*60000)).toISOString().slice(0,10);document.getElementById('todo-date').value=localDate;updatePreview()}
function addItem(){if(items.length>=MAX)return;items.push('');renderItems();setTimeout(()=>{const inputs=document.querySelectorAll('.item-row input');if(inputs[items.length-1])inputs[items.length-1].focus()},50)}
function removeItem(i){items.splice(i,1);renderItems();updatePreview()}
function renderItems(){const wrap=document.getElementById('items-wrap');wrap.innerHTML=items.map((v,i)=>'<div class="item-row"><input type="text" maxlength="20" placeholder="待办内容..." value="'+v.replace(/"/g,'&quot;')+'" oninput="items['+i+']=this.value;updatePreview()" onkeydown="if(event.key===\'Enter\'&&'+i+'===items.length-1&&items.length<'+MAX+')addItem()"><button class="del-btn" onclick="removeItem('+i+')" title="删除">\u2715</button></div>').join('');document.getElementById('add-btn').style.display=items.length>=MAX?'none':''}
function updatePreview(){const date=document.getElementById('todo-date').value;const filled=items.filter(v=>v.trim());const pv=document.getElementById('preview');if(!date&&filled.length===0){pv.style.display='none';return}pv.style.display='block';if(date){const d=new Date(date+'T00:00:00');document.getElementById('pv-date').textContent=d.toLocaleDateString('zh-CN',{month:'long',day:'numeric',weekday:'short'})}else{document.getElementById('pv-date').textContent=''}document.getElementById('pv-items').innerHTML=filled.map(v=>'<div class="preview-item">'+escapeHtml(v)+'</div>').join('')||'<div class="preview-item" style="color:#a1a1aa">暂无待办</div>'}
function escapeHtml(s){return s.replace(/&/g,"&amp;").replace(/</g,"&lt;").replace(/>/g,"&gt;").replace(/"/g,"&quot;").replace(/'/g,"&#039;")}
async function sendToESP32(){const date=document.getElementById('todo-date').value;const filled=items.filter(v=>v.trim());if(!date){setStatus('请选择日期','err');return}if(filled.length===0){setStatus('请至少添加一条待办','err');return}const btn=document.getElementById('send-btn');btn.disabled=true;btn.textContent='发送中...';setStatus('');const payload={date:date,todos:filled};try{const res=await fetch('/api/todos',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(payload)});if(res.ok){setStatus('已发送，墨水屏正在刷新','ok')}else{setStatus('发送失败('+res.status+')','err')}}catch(e){setStatus('无法连接到墨水屏，确认设备在同一网络','err')}btn.disabled=false;btn.textContent='发送到墨水屏'}
function setStatus(msg,type){const el=document.getElementById('status');el.textContent=msg;el.className='status'+(type?' '+type:'')}
setToday();addItem();
</script>
</body>
</html>
)raw";
