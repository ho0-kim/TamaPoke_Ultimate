'use strict';
const WifiPanel = (() => {
  const hex = s => Array.from(new TextEncoder().encode(s), b => b.toString(16).padStart(2,'0')).join('');
  const text = s => new TextDecoder().decode(Uint8Array.from(s.match(/../g)||[], x=>parseInt(x,16)));
  function command(rev,i,name,flags,key,mode,trial) {
    const id=hex(name), secret=hex(key);
    if (!id || id.length>64 || /[\0-\x1f\x7f]/.test(name+key)) throw Error('SSID: 1–32 bytes');
    if (mode==='new' && !(secret.length>=16 && secret.length<=126 || /^[a-fA-F0-9]{64}$/.test(key)))
      throw Error('WPA: 8–63 bytes / 64 hex');
    return [trial?'try':'put',rev,i,flags,id,mode==='new'?secret:mode].join(' ');
  }
  async function execute(send,cmd,wait) {
    let data=await send(cmd);
    const ticket=data.ticket;
    if (data.state!==1 || cmd==='list') return data;
    for (let i=0;i<40 && data.task;i++) {
      await wait(700);
      data=await send('list');
      if (data.ticket!==ticket) throw Error('Reload the list');
    }
    return data;
  }
  function mount(root,run,phone=false) {
    const translate = !phone && globalThis.translateWifi;
    const ko=!translate && navigator.language.startsWith('ko');
    const tr=(k,e)=>translate ? translate(e) : ko?k:e;
    const msg=ko?['대기','연결 중','성공','네트워크 없음','인증 실패','인터넷 연결 실패','요청 실패','사용 중입니다. 잠시 후 다시 시도하세요.','이름 또는 암호를 확인하세요.','10개까지 저장할 수 있습니다.','저장 공간을 확인하세요.','목록이 변경되었습니다. 다시 불러오세요.','기기에서 Wi-Fi를 켜세요.','저장 완료']:
      ['Ready','Connecting','Success','Network not found','Authentication failed','Internet unavailable','Request failed','Busy. Try again.','Check name and password.','Limit of 10 reached','Storage error','List changed. Reload.','Enable Wi-Fi on the device.','Saved'];
    if (translate) msg.forEach((label, i) => { msg[i]=translate(label); });
    let current,working=false;
    const node=(parent,tag,label='')=>{
      const n=document.createElement(tag); n.textContent=label; parent.append(n); return n;
    };
    const button=(parent,label,action)=>{
      const b=node(parent,'button',label); b.type='button'; b.onclick=action; return b;
    };
    const row=p=>{ const el=node(p,'div');el.className='wifi-row';return el; };
    const controls=row(root);
    button(controls,tr('목록 불러오기','Load networks'),()=>request('list'));
    button(controls,tr('주변 검색','Scan nearby'),()=>request('scan'));
    if(phone) button(controls,tr('설정 종료','End session'),()=>request('close'));
    const status=node(root,'p');status.setAttribute('role','status');
    const list=node(root,'div'),editor=node(root,'div'),scan=node(root,'div');
    async function request(cmd) {
      if(working)return;
      working=true;
      status.textContent=tr('기기 응답 대기 중…','Waiting for device…');
      root.setAttribute('aria-busy','true');
      root.inert=true;
      try {
        const data=await run(cmd);
        if(!data) throw Error(tr('연결이 취소되었습니다.','Connection cancelled.'));
        if(cmd==='close') {root.replaceChildren();node(root,'p',tr('설정을 종료했습니다.','Session ended.'));return;}
        status.textContent=(data.off?msg[12]+' ':'')+(msg[data.state]||'')+(data.task?' …':'');
        if(cmd==='list' || data.state===13 || data.state===2 || cmd==='scan' || data.state===11) {
          current=data;
          render();
        }
        if(phone && cmd.startsWith('try ') && data.state===13) {
          status.textContent=tr('저장 완료. 임시 Wi-Fi를 종료합니다.','Saved. Closing setup Wi-Fi.');
          await run('close').catch(()=>{});
          root.replaceChildren(status);
        }
      } catch(e) {status.textContent=e.message;}
      finally {root.inert=false;root.removeAttribute('aria-busy');working=false;}
    }
    function edit(i,initial='',open=false) {
      editor.replaceChildren();
      const item=current.profiles[i];
      node(editor,'h4',item?tr('네트워크 수정','Edit network'):tr('네트워크 추가','Add network'));
      const field=(title,type)=>{
        const label=node(editor,'label',title+' ');
        const el=node(label,'input');el.type=type;el.autocomplete='off';return el;
      };
      const name=field('SSID','text');name.value=item?text(item[0]):initial;
      const mode=node(editor,'select');
      mode.setAttribute('aria-label',tr('암호 설정','Password mode'));
      if (item) node(mode,'option',tr('기존 암호 유지','Keep current password')).value='keep';
      node(mode,'option',tr('새 암호','New password')).value='new';
      node(mode,'option',tr('암호 없는 공개망','Open network')).value='open';
      if (!item && open) mode.value='open';
      const key=field(tr('비밀번호','Password'),'password');
      key.autocomplete='new-password';
      mode.onchange=()=>{key.value='';key.parentElement.hidden=mode.value!=='new';};
      mode.onchange();
      const checks=[tr('자동 연결','Auto join'),tr('숨김','Hidden'),tr('데이터 절약','Metered')].map((label,j)=>{
        const box=field(label,'checkbox'); box.checked=!!((item?item[1]:1)&(1<<j));return box;
      });
      const buttons=row(editor);
      function save(trial) {
        try {
          if(item && mode.value==='keep' && name.value!==text(item[0]))
            throw Error(tr('이름을 변경할 때는 암호를 다시 설정하세요.','Set a new password when renaming.'));
          const flags=checks.reduce((n,b,j)=>n+(b.checked?1<<j:0),0);
          const cmd=command(current.revision,i,name.value,flags,key.value,mode.value,trial);
          key.value='';
          request(cmd);
        } catch(e) {status.textContent=e.message;}
      }
      button(buttons,tr('테스트 후 저장','Test & save'),()=>save(true));
      if(!phone || item) button(buttons,phone?tr('옵션만 저장','Save options'):tr('테스트 없이 저장','Save offline'),()=>save(false));
      button(buttons,tr('취소','Cancel'),()=>editor.replaceChildren());
      editor.scrollIntoView({block:'nearest'});
    }
    function render() {
      list.replaceChildren();editor.replaceChildren();scan.replaceChildren();
      const {profiles,revision}=current;
      node(list,'h4',tr('저장된 네트워크','Saved networks')+' · '+profiles.length+'/10');
      profiles.forEach(([id,flags,last,locked,blocked],i)=>{
        const name=text(id);
        const r=row(list);
        node(r,'strong',(i+1)+'. '+name);
        node(r,'small',[(flags&1?'Auto':'Manual'),flags&2?'Hidden':'',flags&4?'Metered':'',locked?'WPA':'Open',blocked?msg[4]:'',
          last?new Date(last*1000).toISOString().slice(0,16).replace('T',' '):''].filter(Boolean).join(' · '));
        if(i)button(r,'↑',()=>request('move '+revision+' '+i+' '+(i-1)));
        if(i+1<profiles.length)button(r,'↓',()=>request('move '+revision+' '+i+' '+(i+1)));
        button(r,tr('수정','Edit'),()=>edit(i));
        button(r,tr('테스트','Test'),()=>request('test '+revision+' '+i));
        button(r,tr('삭제','Delete'),()=>{
          if(confirm(tr('삭제할까요? ','Delete network? ')+name))request('del '+revision+' '+i);
        });
      });
      if(profiles.length<10)button(list,tr('＋ 네트워크 추가','+ Add network'),()=>edit(profiles.length));
      if(current.scan.length)node(scan,'h4',tr('주변 네트워크','Nearby networks'));
      current.scan.forEach(([id,signal,open])=>{
        const i=profiles.findIndex(p=>p[0]===id);
        button(scan,text(id)+' · '+signal+' dBm · '+(open?'Open':'WPA'),()=>edit(i<0?profiles.length:i,text(id),open));
      });
    }
    if(phone)request('list');
  }
  return {hex,text,command,execute,mount};
})();
if(typeof module!=='undefined')module.exports=WifiPanel;
