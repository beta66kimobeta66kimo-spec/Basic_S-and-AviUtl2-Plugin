'use strict';
const $ = s => document.querySelector(s);
const $$ = s => [...document.querySelectorAll(s)];
const pageNames = {shell:'Shell 結構說明',main:'Main Editor',dataset:'Dataset Workspace',dashboard:'Dashboard',workflow:'Workflow',mindmap:'Mind Map',components:'Components'};
let currentPage = '', lastWorkspace = 'main', toastTimer;

// Local presentation only. One animation per target; retarget from the current
// computed frame, cancel old completion callbacks, never queue animations.
const running = new Map();
const systemReduced = matchMedia('(prefers-reduced-motion: reduce)');
function motionMode() {
  const mode = document.documentElement.dataset.motion;
  return mode === 'disabled' ? mode : systemReduced.matches ? 'reduced' : mode;
}
function transition(el, target, duration = 200, done = () => {}) {
  const style = getComputedStyle(el), from = {};
  for (const key of Object.keys(target)) from[key] = style[key];
  const old = running.get(el);
  if (old) { old.onfinish = null; old.cancel(); running.delete(el); }
  Object.assign(el.style, target);
  const mode = motionMode();
  if (mode === 'disabled' || !el.animate) { done(); return; }
  const end = {...target};
  if (mode === 'reduced') {
    for (const key of Object.keys(end)) if (key !== 'opacity') { delete from[key]; delete end[key]; }
    duration = 80;
  }
  if (!Object.keys(end).length) { done(); return; }
  const animation = el.animate([from,end], {duration,easing:'cubic-bezier(.33,0,.67,1)'});
  running.set(el,animation);
  animation.onfinish = () => { if (running.get(el) === animation) { running.delete(el); done(); } };
}
function settleMotion() {
  for (const animation of [...running.values()]) animation.finish();
  document.documentElement.dataset.effectiveMotion = motionMode();
}
systemReduced.addEventListener('change',settleMotion);
function enter(el, duration = 200) {
  el.style.opacity = '0'; el.style.transform = motionMode() === 'normal' ? 'translateY(5px)' : 'none';
  transition(el,{opacity:'1',transform:'translateY(0px)'},duration);
}
function showPage(name) {
  if (!pageNames[name]) name = 'main';
  if (name === currentPage) return;
  closeMenu(false);
  $$('.page').forEach(p => {
    const a = running.get(p); if (a) { a.onfinish = null; a.cancel(); running.delete(p); }
    p.hidden = p.id !== name;
  });
  currentPage = name;
  if (!['shell','components'].includes(name)) lastWorkspace = name;
  $$('[data-page]').forEach(b => b.dataset.page === name ? b.setAttribute('aria-current','page') : b.removeAttribute('aria-current'));
  $('#review-page').value = ['shell','components'].includes(name) ? name : 'workspace';
  $('#crumb').textContent = pageNames[name];
  $('#global-inspector').disabled = ['shell','components'].includes(name);
  $('#global-inspector').setAttribute('aria-expanded',String(!$('html').classList.contains('inspector-collapsed')));
  history.replaceState(null,'','#'+name);
  const page = $('#'+name); page.scrollTop = 0; enter(page);
  requestAnimationFrame(positionTabIndicator);
}
function notify(text) {
  $('#toast').textContent = text; $('#toast').classList.add('visible');
  clearTimeout(toastTimer); toastTimer = setTimeout(() => $('#toast').classList.remove('visible'),2600);
}

// Future Dataset Workspace framing: mock datasets only, no imports or storage.
const datasetArea = document.createElement('div'); datasetArea.className = 'dataset-workbench';
const tablePanel = $('#dataset .table-panel'); tablePanel.before(datasetArea);
datasetArea.innerHTML = `<aside class="dataset-list"><div class="toolbar"><strong>Datasets</strong><span class="badge">FUTURE</span></div><div class="dataset-list-body"><button class="selected" data-dataset="response" aria-pressed="true">Response dataset<small>8 rows · 4 columns</small></button><button data-dataset="calibration" aria-pressed="false">Calibration sample<small>4 rows · 4 columns</small></button><p class="hint">獨立資料模式，不需要建立圖表。此處為未來工作空間預留。</p><button data-demo="匯入入口已預留；未讀取檔案">匯入資料…</button><button data-demo="匯出入口已預留；未寫入檔案">匯出資料…</button></div></aside><div class="dataset-center"></div><aside class="workspace-inspector column-inspector"><div class="toolbar"><strong>Column Inspector</strong></div><div class="inspector-body"><label>欄位<select id="column-choice"><option>Response</option><option>Observation</option><option>Group</option></select></label><dl class="metadata" id="column-metadata"></dl><label>數值顯示<select id="number-format"><option value="auto">Auto · 6 significant digits</option><option value="raw">原始數值表示</option><option value="scientific">Scientific · 6 significant digits</option></select></label><p class="hint">只影響顯示；原始值可於儲存格 tooltip 或編輯對話框查看。Missing 保留獨立狀態。</p></div></aside>`;
$('.dataset-center').append(tablePanel);
$('#dataset .data-meta').innerHTML = '<span class="badge">獨立 Dataset Workspace · FUTURE</span><span id="dataset-source">Source: synthetic / in-memory</span><span id="dataset-count"></span><span id="data-revision"></span>';
$('#dataset .subtitle').textContent = '資料處理獨立於圖表；多資料集、型別、單位與來源維持可見。';
$('#dataset .design-note p').textContent = '本輪預留多資料集與欄位 Inspector，不新增匯入／匯出或資料計算能力。選取、Active、Binding 仍是不同語意，切換範例不會建立圖表。';

// Replace the review-only hero with a compact desktop anatomy explanation.
$('#shell .hero-workspace').innerHTML = '<div><span class="badge">桌面 Shell 層級</span><h2>文件 → 工作空間 → 局部操作</h2><p>上方審閱列只控制原型。左側工作空間列、文件分頁、局部 toolbar、Inspector 與底部狀態列為產品布局提案。</p><div class="button-row"><button class="primary" data-goto="main">Main Editor</button><button data-goto="dataset">Dataset · Future</button></div></div>';
$('#shell .workspace-cards').innerHTML = ['dashboard','workflow','mindmap'].map(name => `<button class="workspace-card" data-goto="${name}"><svg><use href="#i-${name==='dashboard'?'grid':'flow'}"/></svg><h3>${pageNames[name]}</h3><p>共用 toolbar、Inspector、selection 與狀態列</p><span>檢視代表性布局 →</span></button>`).join('');
$('#shell .design-note p').textContent = '這是桌面資訊架構說明頁，不是新增正式首頁。共用導航可映射既有入口；Settings 保留後續設計範圍，不新增業務功能。';
$('.app-footer').innerHTML = '<span><span class="dot"></span> Ready · 本機合成資料 · 不連接正式引擎</span><span>Minimal Research / B.2 · 設計審閱</span>';

$$('[data-page]').forEach(b => b.onclick = () => showPage(b.dataset.page));
$$('[data-goto]').forEach(b => b.onclick = () => showPage(b.dataset.goto));
$('#review-page').onchange = e => showPage(e.target.value === 'workspace' ? lastWorkspace : e.target.value);
window.addEventListener('hashchange',() => showPage(location.hash.slice(1)));
for (const key of ['theme','density','motion']) $('#'+key).onchange = e => {
  document.documentElement.dataset[key] = e.target.value;
  if (key === 'theme') swatches();
  if (key === 'motion') settleMotion();
  requestAnimationFrame(positionTabIndicator);
};
$('#global-inspector').onclick = () => {
  const collapsed = document.documentElement.classList.toggle('inspector-collapsed');
  $('#global-inspector').setAttribute('aria-expanded',String(!collapsed));
  $$('.inspector,.workspace-inspector').forEach(el => el.inert = collapsed);
};
function swatches() {
  $('#swatches').replaceChildren();
  for (const name of ['canvas','panel','text','accent','selected','error']) {
    const color = getComputedStyle(document.documentElement).getPropertyValue('--'+name).trim();
    const card = document.createElement('div'); card.className = 'swatch';
    const chip = document.createElement('div'); chip.className = 'swatch-color'; chip.style.background = color;
    const p = document.createElement('p'); p.textContent = name;
    const small = document.createElement('small'); small.textContent = color;
    p.append(small); card.append(chip,p); $('#swatches').append(card);
  }
}
$$('[data-demo]').forEach(b => b.onclick = () => notify(b.dataset.demo));
$('#select-demo').onclick = e => {
  const active = e.currentTarget.getAttribute('aria-pressed') !== 'true';
  e.currentTarget.setAttribute('aria-pressed',String(active)); e.currentTarget.classList.toggle('selected',active);
};
const chartState = () => ({title:$('#chart-title').value,grid:$('#show-grid').checked,points:$('#show-points').checked,width:Number($('#line-width').value),kind:$('#chart-kind').selectedIndex});
let applied = chartState();
const sameChart = (a,b) => Object.keys(a).every(k => a[k] === b[k]);
function renderChart() {
  const s = chartState(), scatter = s.kind === 1;
  $('.chart-meta h2').textContent = s.title || 'Untitled chart';
  $('.chart .gridline').style.opacity = s.grid ? '1' : '0';
  $('.chart .points').style.opacity = scatter || s.points ? '1' : '0';
  $('.chart .accent-line').style.strokeWidth = s.width;
  $('.chart .accent-line').style.opacity = scatter ? '0' : '1';
  $('#show-points').disabled = scatter;
  $('#show-points').closest('label').title = scatter ? 'Scatter 必須顯示觀測點；此偏好只作用於 Line。' : '';
  $('#line-width').disabled = scatter;
  $('#line-value').textContent = s.width;
  const dirty = !sameChart(s,applied);
  $('#draft-status').textContent = dirty ? '未套用 · Draft' : '已套用示意';
  $('#main .title-tag').textContent = dirty ? 'Draft' : 'Applied';
  $('#apply-chart').disabled = !dirty;
}
$$('#chart-controls input,#chart-controls select').forEach(el => el.addEventListener('input',renderChart));
$('#apply-chart').onclick = () => { applied = chartState(); renderChart(); notify('已套用至原型；未寫入正式資料'); };
$('#reset-chart').onclick = () => {
  $('#chart-title').value = applied.title; $('#show-grid').checked = applied.grid;
  $('#show-points').checked = applied.points; $('#line-width').value = applied.width;
  $('#chart-kind').selectedIndex = applied.kind; renderChart();
};
$('#inspector-page').onchange = e => {
  const chart = e.target.selectedIndex === 0; $('#chart-controls').hidden = !chart;
  $('#inspector-note').textContent = chart ? 'Scatter 保留觀測點；此原型不進行統計運算。' : e.target.value+'：保留既有功能；本輪未完整展開，不代表正式功能移除。';
};

const datasets = {
  response:{name:'Response dataset',revision:1,rows:[['OBS-001','A',20],['OBS-002','A',33.123456789],['OBS-003','B',0.00000042],['OBS-004','B',55],['OBS-005','A',null],['OBS-006','B',70],['OBS-007','A',65],['OBS-008','B',89]]},
  calibration:{name:'Calibration sample',revision:1,rows:[['CAL-001','Reference',1e8],['CAL-002','Reference',-0.0000000042],['CAL-003','Control',0],['CAL-004','Control',null]]}
};
let datasetKey = 'response', selected = 0, returnFocus;
const currentData = () => datasets[datasetKey];
function formatNumber(value, mode = $('#number-format').value) {
  if (value === null) return 'Missing';
  if (!Number.isFinite(value)) return String(value);
  if (mode === 'raw') return String(value);
  if (mode === 'scientific') return value.toExponential(5);
  return new Intl.NumberFormat('en-US',{maximumSignificantDigits:6,useGrouping:false,notation:value!==0&&(Math.abs(value)<0.0001||Math.abs(value)>=1e7)?'scientific':'standard'}).format(value);
}
function renderRows() {
  const data = currentData(), body = $('#data-table tbody'); body.replaceChildren();
  data.rows.forEach((r,i) => {
    const tr = document.createElement('tr'); tr.tabIndex = i === selected ? 0 : -1;
    tr.setAttribute('aria-selected',String(i===selected));
    [String(i+1).padStart(2,'0'),r[0],r[1],formatNumber(r[2]),r[2]===null?'Missing':'Finite'].forEach((value,j) => {
      const td = document.createElement('td'); td.textContent = value;
      if (value==='Missing') td.className = 'missing';
      if (j===3) td.title = r[2]===null ? 'Missing：無觀測值，不是零' : '原始值：'+String(r[2]);
      tr.append(td);
    });
    tr.onclick = () => selectRow(i);
    tr.onkeydown = e => {
      if (e.key==='Enter') { e.preventDefault(); selectRow(i); openDialog(); }
      else if (e.key==='ContextMenu'||(e.shiftKey&&e.key==='F10')) { e.preventDefault(); const r=tr.getBoundingClientRect(); openMenu(r.left+20,r.bottom,tr); }
      else if (['ArrowDown','ArrowUp','Home','End'].includes(e.key)) {
        e.preventDefault(); selectRow(e.key==='Home'?0:e.key==='End'?data.rows.length-1:Math.max(0,Math.min(data.rows.length-1,i+(e.key==='ArrowDown'?1:-1))));
        body.children[selected].focus();
      }
    };
    tr.oncontextmenu = e => { e.preventDefault(); selectRow(i); openMenu(e.clientX,e.clientY,tr); };
    body.append(tr);
  });
  $('#dataset-title').textContent = data.name;
  $('#selection-info').textContent = '已選取第 '+(selected+1)+' 列';
  $('#dataset-count').textContent = data.rows.length+' rows × 4 columns';
  $('#data-revision').textContent = '原型 revision '+data.revision;
  columnMetadata();
}
function selectRow(i) {
  selected = i;
  $$('#data-table tbody tr').forEach((r,j) => { r.tabIndex = j===i?0:-1; r.setAttribute('aria-selected',String(j===i)); });
  $('#selection-info').textContent = '已選取第 '+(i+1)+' 列';
}
function columnMetadata() {
  const i = $('#column-choice').selectedIndex;
  const values = [['Type',i===0?'Numeric':i===1?'Textual':'Categorical'],['Unit',i===0?'a.u.':'—'],['Source','Synthetic / in-memory'],['Missing',i===0?String(currentData().rows.filter(r=>r[2]===null).length):'0'],['Chart binding','未連接圖表']];
  $('#column-metadata').replaceChildren();
  for (const [key,value] of values) { const dt=document.createElement('dt'),dd=document.createElement('dd');dt.textContent=key;dd.textContent=value;$('#column-metadata').append(dt,dd); }
}
$$('[data-dataset]').forEach(b => b.onclick = () => {
  datasetKey=b.dataset.dataset;selected=0;
  $$('[data-dataset]').forEach(x=>{x.classList.toggle('selected',x===b);x.setAttribute('aria-pressed',String(x===b));});
  renderRows(); enter($('.dataset-center'));
});
$('#number-format').onchange = renderRows; $('#column-choice').onchange = columnMetadata;

function openDialog() {
  const dialog=$('#edit-dialog'), row=currentData().rows[selected];
  if (dialog.open) return;
  returnFocus=document.activeElement;
  $('#row-description').textContent=currentData().name+' / '+row[0]+' / Group '+row[1];
  $('#edit-value').value=row[2]??'';$('#edit-missing').checked=row[2]===null;
  $('#edit-value').disabled=$('#edit-missing').checked;$('#edit-value').required=!$('#edit-missing').checked;
  $('#validation-error').textContent='';$('#edit-value').removeAttribute('aria-invalid');
  dialog.inert=false;dialog.showModal();enter(dialog,200);
  ($('#edit-missing').checked?$('#edit-missing'):$('#edit-value')).focus();
}
function closeDialog() {
  const dialog=$('#edit-dialog'); if(!dialog.open||dialog.inert)return;
  dialog.inert=true;
  transition(dialog,{opacity:'0',transform:motionMode()==='normal'?'translateY(5px)':'none'},140,()=>{
    dialog.close();dialog.inert=false;
    if(returnFocus?.isConnected)returnFocus.focus();else if(!$('#dataset').hidden)$('#data-table tbody').children[selected].focus();
  });
}
$('#edit-data').onclick=openDialog;$('#dialog-demo').onclick=openDialog;
$('#close-dialog').onclick=closeDialog;$('#cancel-dialog').onclick=closeDialog;
$('#edit-dialog').addEventListener('cancel',e=>{e.preventDefault();closeDialog();});
$('#edit-missing').onchange=e=>{$('#edit-value').disabled=e.target.checked;$('#edit-value').required=!e.target.checked;$('#validation-error').textContent='';$('#edit-value').removeAttribute('aria-invalid');};
$('#edit-form').onsubmit=e=>{
  e.preventDefault();if($('#edit-dialog').inert)return;
  const value=$('#edit-value').value.trim(), missing=$('#edit-missing').checked;
  if(!missing&&(value===''||!Number.isFinite(Number(value)))){$('#validation-error').textContent='請輸入有限數值，或勾選 Missing。';$('#edit-value').setAttribute('aria-invalid','true');$('#edit-value').focus();return;}
  const next=missing?null:Number(value), data=currentData();
  if(!Object.is(data.rows[selected][2],next)){data.rows[selected][2]=next;data.revision++;}
  renderRows();closeDialog();notify('已完成原型編輯；未連接正式引擎');
};

// Interruptible sections share CSS retargeting; no persistent animation loop.
$('#motion-demo').onclick=()=>{const active=$('#motion-demo').getAttribute('aria-expanded')!=='true';$('#motion-demo').setAttribute('aria-expanded',String(active));$('#motion-demo').textContent=active?'收合面板':'展開面板';$('#motion-panel').classList.toggle('open',active);$('#motion-panel').inert=!active;};
const details=$('#components details'), summary=details.querySelector('summary');
const sectionButton=document.createElement('button');sectionButton.className='section-toggle';sectionButton.textContent=summary.textContent;sectionButton.setAttribute('aria-expanded','true');sectionButton.setAttribute('aria-controls','advanced-section');
const section=document.createElement('div');section.id='advanced-section';section.className='motion-wrap open';section.innerHTML='<div><div class="motion-content">保留區段展開狀態的概念；不新增正式持久化。</div></div>';
details.replaceWith(sectionButton,section);
sectionButton.onclick=()=>{const open=sectionButton.getAttribute('aria-expanded')!=='true';sectionButton.setAttribute('aria-expanded',String(open));section.classList.toggle('open',open);section.inert=!open;};

const tabs=$$('[role=tab]'), tabIndicator=document.createElement('span');tabIndicator.className='sliding-indicator';tabIndicator.setAttribute('aria-hidden','true');$('.tabs').append(tabIndicator);
function positionTabIndicator() { const active=$('[role=tab][aria-selected=true]');if(!active||active.offsetWidth===0)return;tabIndicator.style.width=active.offsetWidth+'px';tabIndicator.style.transform='translateX('+active.offsetLeft+'px)'; }
function activateTab(i){tabs.forEach((t,j)=>{t.setAttribute('aria-selected',String(i===j));t.tabIndex=i===j?0:-1;});$('#tab-panel').setAttribute('aria-labelledby',tabs[i].id);$('#tab-panel').textContent=i?'格式只作用於 presentation；原始值與統計結果不被 UI 重算。':'圖表顯示設定示意';positionTabIndicator();}
tabs.forEach((t,i)=>{t.onclick=()=>activateTab(i);t.onkeydown=e=>{if(['ArrowLeft','ArrowRight','Home','End'].includes(e.key)){e.preventDefault();const j=e.key==='Home'?0:e.key==='End'?tabs.length-1:(i+(e.key==='ArrowLeft'?-1:1)+tabs.length)%tabs.length;activateTab(j);tabs[j].focus();}};});
window.addEventListener('resize',()=>{positionTabIndicator();closeMenu(false);});

let menuOrigin, menuOpen=false;
function openMenu(x,y,origin) {
  menuOrigin=origin;menuOpen=true;const menu=$('#context-menu'),wasHidden=menu.hidden;
  menu.hidden=false;menu.inert=false;
  menu.style.left=Math.max(8,Math.min(x,innerWidth-228))+'px';menu.style.top=Math.max(8,Math.min(y,innerHeight-menu.offsetHeight-8))+'px';
  if(wasHidden){menu.style.opacity='0';menu.style.transform=motionMode()==='normal'?'translateY(-4px)':'none';}
  transition(menu,{opacity:'1',transform:'translateY(0px)'},140);
  $('#context-demo').setAttribute('aria-expanded','true');$('#menu-edit').focus();
}
function closeMenu(restore=true) {
  const menu=$('#context-menu');if(menu.hidden||!menuOpen)return;
  menuOpen=false;menu.inert=true;$('#context-demo').setAttribute('aria-expanded','false');
  if(restore&&menuOrigin?.isConnected)menuOrigin.focus();
  transition(menu,{opacity:'0',transform:motionMode()==='normal'?'translateY(-4px)':'none'},140,()=>{if(!menuOpen)menu.hidden=true;});
}
$('#context-demo').onclick=e=>{if(menuOpen){closeMenu();return;}const r=e.currentTarget.getBoundingClientRect();openMenu(r.left,r.bottom+6,e.currentTarget);};
$('#menu-edit').onclick=()=>{closeMenu();openDialog();};
$('#menu-first').onclick=()=>{selectRow(0);closeMenu();notify('已選取目前示例資料第一列');};
document.addEventListener('pointerdown',e=>{if(menuOpen&&!e.target.closest('#context-menu,#context-demo'))closeMenu(false);});
$('#context-menu').onkeydown=e=>{const items=$$('#context-menu button'),i=items.indexOf(document.activeElement);if(e.key==='Escape'){e.preventDefault();closeMenu();}else if(e.key==='Tab'){closeMenu(false);}else if(['ArrowDown','ArrowUp','Home','End'].includes(e.key)){e.preventDefault();items[e.key==='Home'?0:e.key==='End'?items.length-1:(i+(e.key==='ArrowDown'?1:-1)+items.length)%items.length].focus();}};

for(const [selector,attribute,target] of [['[data-card]','card','#card-name'],['[data-node]','node','#node-name'],['[data-map]','map','#map-name']]) {
  $$(selector).forEach(b=>{b.setAttribute('aria-pressed',String(b.classList.contains('selected')));b.onclick=()=>{$$(selector).forEach(x=>{x.classList.toggle('selected',x===b);x.setAttribute('aria-pressed',String(x===b));});const el=$(target);if(el.tagName==='INPUT')el.value=b.dataset[attribute];else el.textContent=b.dataset[attribute];};});
}
swatches();renderRows();renderChart();settleMotion();showPage(location.hash.slice(1)||'main');
