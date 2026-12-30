'use strict';
header();
const sidebar = document.querySelector('aside nav');
const main = document.querySelector('main');
const search = document.querySelector('input');
const mobile = document.querySelector('#mobile');
search.placeholder = searchName;
search.setAttribute('aria-label',searchName);
mobile.setAttribute('aria-label', guideName);
for (const c of chapters) mobile.add(new Option(c.title,c.id));
const fold = s => s.normalize('NFD').replace(/[\u0300-\u036f]/g,'').toLowerCase().trim();

function navigation() {
  const q = fold(search.value);
  sidebar.replaceChildren();
  let group;
  chapters.forEach((c,i) => {
    const lines = [c.section,c.title,c.description,...c.parts.flatMap(p=>[p.title,p.text,...p.rows.flat()])];
    const hit = lines.find(line=>fold(line).includes(q));
    if (q && !hit) return;
    if (group !== c.section) {
      group = c.section;
      sidebar.append(el('h3',group));
    }
    const a = menuItem(i+1,c.title,c.id);
    if (c.id === mobile.value) a.setAttribute('aria-current','page');
    if (q && hit!==c.title) a.lastChild.append(el('small',hit));
    a.onclick = () => {
      search.value = '';
      if (mobile.value === c.id) render();
    };
    sidebar.append(a);
  });
  if (!sidebar.childElementCount) sidebar.append(el('p',noResults));
  sidebar.classList.toggle('results',!!q);
}
function tableFor(p, section, moves) {
  const table = el('table');
  if (moves) {
    const head = table.createTHead().insertRow();
    for (const label of [t('@MOVES'),t('Type|타입|属性|Tipo|Type|Typ|Tipo|Tipo|タイプ'),t('Power|위력|威力|Potencia|Puissance|Stärke|Potenza|Poder|威力'),'PP'])
      head.append(el('th',label));
    const filter = el('input');
    filter.type = 'search';
    filter.placeholder = head.cells[0].textContent+' / '+head.cells[1].textContent;
    filter.setAttribute('aria-label',filter.placeholder);
    const count = el('output',String(p.rows.length));
    filter.oninput = () => {
      let visible = 0;
      for (const row of table.tBodies[0].rows) {
        row.hidden = !fold(row.cells[0].textContent+' '+row.cells[1].textContent).includes(fold(filter.value));
        if (!row.hidden) visible++;
      }
      count.textContent = visible || noResults;
    };
    const controls = el('div',null,'filter');
    controls.append(filter,count);
    section.append(controls);
  }
  const body = table.createTBody();
  for (const values of p.rows) {
    const row = body.insertRow();
    values.forEach((value,i)=>row.append(el(i?'td':'th',value)));
  }
  section.append(table);
}
function render() {
  const c = chapters.find(item=>item.id===location.hash.slice(1)) || chapters[0];
  const i = chapters.indexOf(c);
  document.title = c.title+' · TamaPoke Ultimate';
  main.replaceChildren(hero(c.title,c.description,c.shot));
  if (c.id==='dex') renderDex();
  for (const p of c.parts) {
    const section = el('section');
    const body = el('div',null,'copy');
    body.append(el('h2',p.title));
    if (p.text) body.append(el('p',p.text));
    if (p.rows.length) tableFor(p,body,c.id==='moves');
    if ((c.id==='start' || c.id==='wifi') && p===c.parts[0])
      body.append(link(installerName+' →','../index.html?lang='+lang+(c.id==='wifi'?'#network':''),'action'));
    section.append(body);
    if (p.shot) section.append(screenshot(p.shot,p.title));
    main.append(section);
  }
  const footer = el('footer');
  if (i) footer.append(link('← '+chapters[i-1].title,'#'+chapters[i-1].id));
  if (i+1<chapters.length) footer.append(link(chapters[i+1].title+' →','#'+chapters[i+1].id,'action'));
  main.append(footer);
  search.value = '';
  mobile.value = c.id;
  navigation();
  window.scrollTo(0,0);
  const current = sidebar.querySelector('[aria-current]');
  if (current.offsetParent) current.scrollIntoView({block:'nearest'});
}
mobile.onchange = () => {location.hash = mobile.value;};
search.oninput = navigation;
window.addEventListener('hashchange',render);
window.addEventListener('keydown',e=>{
  if ((e.ctrlKey||e.metaKey) && e.key.toLowerCase()==='k') {
    e.preventDefault();
    search.focus();
  } else if (e.key==='Enter' && document.activeElement===search) {
    sidebar.querySelector('a')?.click();
  } else if (e.key==='Escape' && document.activeElement===search) {
    search.value='';
    navigation();
  }
});
render();
