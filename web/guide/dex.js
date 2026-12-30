'use strict';
const speciesName = n => pick(reference.species[n][0]);
const typeName = n => pick(game.types[n]);
const skillName = n => pick(game.moves[n-1][0]);
function condition(rule) {
  const [,level,bond,gender,period,item,move,task,count,held] = rule;
  const terms = [];
  if (level>1) terms.push('Lv. '+level);
  if (gender) terms.push(gender===1?'@EV_GIRL':'@EV_BOY');
  if (bond) terms.push('@EV_BOND ≥ '+bond);
  if (period) terms.push(period==='day'?'@EV_DAY':'@EV_NIGHT');
  if (item && (task!=='Trade'||held)) terms.push(pick(reference.items[item]));
  if (move) terms.push(skillName(move)+(task==='Uses'?' × '+count:''));
  const tasks = {
    Attack:'@STAT_ATK > @STAT_DEF', Defense:'@STAT_ATK < @STAT_DEF', Equal:'@STAT_ATK = @STAT_DEF',
    Dark:'@EV_TEAM + '+typeName(15), Fairy:'@EV_FAIRY', Rain:'@EV_RAIN', Space:'@EV_SPACE',
    Walk:'@EV_WALK', Wins:'@EV_WINS', Critical:'@EV_CRIT', Damage:'@EV_DAMAGE',
    Recoil:'@EV_RECOIL', Invert:'@EV_INVERT', Spin:'@EV_SPIN', Trip:'@EV_TRIP', Coins:'@COINS'
  };
  if (task==='Trip') {
    const places = {
      863:'Ridge|산등성이|山脊|Sierra|Crête|Kamm|Cresta|Serra|尾根',
      980:'Marsh|습지|湿地|Pantano|Marais|Moor|Palude|Brejo|湿地',
      864:'Cove|포구|海角|Cala|Crique|Lagune|Cala|Enseada|入り江',
      964:'Bay|해안|海湾|Bahía|Baie|Bucht|Baia|Baía|湾'
    };
    terms.push(t('Short trip|단기 여행|短途旅行|Excursión|Excursion|Ausflug|Gita|Passeio|短期旅行')+
      ' / '+t(places[rule[0]])+' '+t('Stamp|스탬프|印章|Sello|Tampon|Stempel|Timbro|Selo|スタンプ'));
  } else if (task==='Trade') {
    const npc = '@EV_NPC'+(held?'':' + '+pick(reference.items[item]));
    terms.push(npc+' / @EV_LINK'+(count?' + '+speciesName(count):''));
  } else if (task==='Ally') terms.push('@EV_TEAM + '+speciesName(count));
  else if (task && task!=='Uses') {
    if (!tasks[task]) throw Error('Missing evolution task: '+task);
    terms.push(tasks[task]+(count>1?' × '+count:''));
  }
  return t(terms.join(' · ')) || 'Lv. '+level;
}
function renderDex() {
  const section = el('section',null,'dex');
  const controls = el('div',null,'filter');
  const query = el('input');
  query.type = 'search';
  query.placeholder = '#133 / '+speciesName(133);
  query.setAttribute('aria-label',query.placeholder);
  const select = el('select');
  select.setAttribute('aria-label','DEX 1025');
  const details = el('div');
  const list = reference.species.slice(1).map(([names],i)=>({
    id:i+1,
    label:'#'+String(i+1).padStart(3,'0')+' '+pick(names),
    keys:names.map(fold)
  }));
  function show(n) {
    details.replaceChildren();
    if (!n) { details.append(el('p',noResults));return; }
    const [,kinds,stats,learn,branches] = reference.species[n];
    details.append(el('h2',speciesName(n)+' · '+kinds.map(typeName).join(' / ')));
    const measures = el('div',null,'stats');
    const labels = lang==='ja' ? ['HP','攻撃','防御','素早さ','特攻','特防'] : ['HP','ATK','DEF','SPE','SpA','SpD'];
    labels.forEach((tag,i)=>{
      const cell = el('span',tag);
      cell.append(el('strong',stats[i]));
      measures.append(cell);
    });
    details.append(measures,el('h3',t('@EV_RULES')));
    if (!branches.length) details.append(el('p',t('@FINAL_FORM')));
    for (const rule of branches) {
      const row = el('div',null,'branch');
      const button = el('button','→ '+speciesName(rule[0]));
      button.onclick = () => {
        query.value='';
        options(rule[0]);
      };
      row.append(button,el('span',condition(rule)));
      details.append(row);
    }
    details.append(el('h3',t('Incoming damage|받는 피해|受到的伤害|Daño recibido|Dégâts reçus|Erlittener Schaden|Danno subito|Dano recebido|受けるダメージ')));
    const fx = new Map();
    reference.effects.forEach((row,i)=>{
      const mult = kinds.reduce((x,k)=>x*row[k]/10,1);
      if (mult!==1) fx.set(mult,[...(fx.get(mult)||[]),typeName(i)]);
    });
    tableFor({rows:[...fx].sort(([a],[b])=>b-a).map(([m,a])=>[m+'×',a.join(' · ')])},details,false);
    details.append(el('h3',t('@MOVES')));
    const rows = learn.map(([id,lv])=>['Lv. '+Math.max(lv,1),skillName(id),typeName(game.moves[id-1][1]),game.moves[id-1][3]+' PP']);
    tableFor({rows},details,false);
  }
  function options(initial) {
    const q = fold(query.value).replace(/^#/,'');
    const found = list.filter(m=>!q || Number(q)===m.id || m.keys.some(name=>name.includes(q)));
    const exact = found.find(m=>m.keys.includes(q));
    if (exact) initial=exact.id;
    select.replaceChildren();
    const fragment = document.createDocumentFragment();
    for (const m of found) fragment.append(new Option(m.label,m.id));
    select.append(fragment);
    select.hidden = found.length===0;
    if (initial) select.value = String(initial);
    show(Number(select.value));
  }
  controls.append(query,select);
  section.append(controls,details);
  main.append(section);
  select.onchange = ()=>show(Number(select.value));
  query.oninput = ()=>options();
  options(133);
}
