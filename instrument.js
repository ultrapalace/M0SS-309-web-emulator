export const model={
 id:309,rate:44100,alt:17,encoder:29,slots:198,ledCount:42,knob:[420,265],
 buttons:[
  [8,160,100,'OSC 2 waveform','PW'],[14,103,154,'TUNE','FINE'],[20,254,148,'HI·LO','K·T'],
  [2,325,148,'SYNC','MONO'],[28,395,100,'OSC 1 waveform','PW'],
  [19,234,288,'OS2','NSE'],[1,313,288,'OS1','OUT'],
  [11,113,389,'CTF','SAVE'],[5,113,468,'RES','LOAD'],[4,214,376,'LFO waveform'],
  [16,214,542,'FRQ','TRPS'],[17,89,560,'ALT'],
  [3,343,376,'A','CH·MD'],[15,343,432,'D','D·TM'],[27,343,487,'S','D·FB'],[21,343,542,'R','D·MX'],
  [6,454,376,'A','R·SZ'],[18,454,432,'D','R·TM'],[0,454,487,'S','R·FB'],[26,454,542,'R','R·MX'],
  [22,193,619,'OS1'],[13,255,619,'PW1'],[7,318,619,'VCF'],[9,380,619,'OS2'],[25,442,619,'PW2'],
  [23,139,662,'LFO','P·MOD'],[10,139,709,'ENV','GLIDE'],[12,139,756,'NSE','CHAN'],[24,139,802,'OS2','LEARN'],
 ],
 leds:[
  [2,160,139,'SAW'],[1,160,177,'SQR'],[0,160,214,'TRI'],
  [3,254,98],[4,254,199],[6,325,98],[5,325,199],
  [7,395,139,'SAW'],[8,395,177,'SQR'],[9,214,419,'SAW'],[10,214,458,'SQR'],[11,214,498,'TRI'],
  [17,139,619,'','≉'],
  ...Array.from({length:11},(_,i)=>[41-i,131+30.5*i,864,'',i]),
 ],
 headings:[
  [162,66,'OSC·2'],[399,66,'OSC·1'],[273,244,'MXR'],
  [75,425,'VCF',-90],[343,353,'ENV'],[454,353,'AMP'],
 ],
 frameLines:[
  [54,232,391,232],[173,330,377,330],[174,578,487,578],[54,833,501,833],
 ],
 sideLabels:[8,28,4],
 logo:[489,150,37],
 routes:{
  cols:[22,13,7,9,25],rows:[23,10,12,24],sources:['LFO','ENV','Noise','OS2'],
  names:['OS1 pitch','OS1 pulse width','Filter cutoff','OS2 pitch','OS2 pulse width'],
  pixels:[[16,15,14,13,12],[18,19,20,21,22],[27,26,25,24,23],[28,29,30]],
  xs:[193,255,318,380,442],ys:[662,709,756,802],
 },
 names:[
  '', 'Amp attack','Amp decay','Amp sustain','Amp release','Mod envelope attack','Mod envelope decay','Mod envelope sustain','Mod envelope release',
  'Filter cutoff','Filter resonance','Oscillator 1 waveform','Oscillator 1 pulse width','Oscillator sync','Oscillator 2 waveform','Oscillator 2 pulse width',
  'Oscillator 2 tuning','Oscillator 2 fine tune','Oscillator 2 range','Oscillator 2 key tracking','Oscillator 1 mix','Oscillator 2 mix','Noise mix',
  'LFO waveform','LFO rate',
 ],
 choices:{11:['SAW','SQR'],13:['OFF','ON'],14:['SAW','SQR','TRI'],18:['LO','HI'],19:['OFF','ON'],23:['SAW','SQR','TRI'],101:['OFF','ON']},
};
for(const [i,name] of Object.entries({
 62:'Poly modulation',63:'Transpose',64:'Glide',65:'Bend up range',66:'Bend down range',
 69:'Reverb size',70:'Chorus mode',71:'Delay time',72:'Delay feedback',73:'Delay mix',
 74:'Reverb time',75:'Reverb feedback',76:'Reverb mix',77:'Output level',100:'MIDI channel',101:'Mono mode',
}))model.names[i]=name;
for(const start of [26,44]){
 let i=start;
 model.routes.pixels.forEach((row,r)=>row.forEach((_,c)=>{
  model.names[i++]=model.routes.sources[r]+' to '+model.routes.names[c]+(start===44?' · PolyMod':'');
 }));
}
