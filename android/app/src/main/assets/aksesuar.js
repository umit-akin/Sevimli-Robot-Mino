/* Mino's on-screen wardrobe. These selections are local presentation settings,
   not robot sensor readings or transferred robot profile fields. */
(function(root,make){
  if(typeof module==='object'&&module.exports)module.exports=make();else root.Aksesuar=make();
})(typeof self!=='undefined'?self:this,function(){
  'use strict';
  const TOP=['none','ears','antenna','hat'], BACK=['none','spikes','dino'];
  const COLORS={pink:'#f18cae',mint:'#78dfca',blue:'#76a7fb',gold:'#f3c76e',purple:'#bc97f4'};
  function normalize(v){
    v=v&&typeof v==='object'?v:{};
    const top=TOP.includes(v.top)?v.top:'none';
    return {top,bow:v.bow===true&&!['ears','antenna'].includes(top),back:BACK.includes(v.back)?v.back:'none',color:Object.prototype.hasOwnProperty.call(COLORS,v.color)?v.color:'pink'};
  }
  function select(v,part,value){
    const n=normalize(v);
    if(part==='top'&&TOP.includes(value)){n.top=value;if(['ears','antenna'].includes(value))n.bow=false;}
    if(part==='bow'){n.bow=value===true;if(n.bow&&['ears','antenna'].includes(n.top))n.top='none';}
    if(part==='back'&&BACK.includes(value))n.back=value;
    if(part==='color'&&Object.prototype.hasOwnProperty.call(COLORS,value))n.color=value;
    return n;
  }
  // Local coordinates relative to the top/front of Mino's head.
  function shape(c,points,fill,stroke='#253d45',width=3){
    c.beginPath();c.moveTo(...points[0]);for(const p of points.slice(1))c.lineTo(...p);c.closePath();c.fillStyle=fill;c.fill();if(stroke){c.strokeStyle=stroke;c.lineWidth=width;c.lineJoin='round';c.stroke();}
  }
  function oval(c,x,y,w,h,fill,angle=0,stroke=null){c.beginPath();c.ellipse(x,y,w,h,angle,0,Math.PI*2);c.fillStyle=fill;c.fill();if(stroke){c.strokeStyle=stroke;c.lineWidth=3;c.stroke();}}
  function draw(c,a,layer,x,y,s,kx,ky){
    a=normalize(a);const color=COLORS[a.color];
    c.save();c.translate(x,y);c.scale(Math.max(.12,kx)*s,Math.max(.2,ky)*s);c.lineJoin='round';c.lineCap='round';
    if(layer==='back'){
      if(a.back!=='none'){
        for(let i=0;i<4;i++){
          const yy=-78+i*40,xx=111+Math.sin(i/3*Math.PI)*12;
          shape(c,[[xx-14,yy-17],[xx+30,yy-13],[xx+8,yy+21]],a.back==='dino'?'#79c9a1':color);
        }
      }
      if(a.top==='ears')for(const side of [-1,1]){
        c.save();c.scale(side,1);
        shape(c,[[68,-80],[80,-155],[129,-105],[130,-74]],'#e5e7df');
        shape(c,[[83,-94],[87,-137],[117,-103],[115,-91]],color,null);
        c.restore();
      }
      if(a.top==='antenna')for(const side of [-1,1]){
        c.save();c.scale(side,1);c.beginPath();c.moveTo(86,-92);c.quadraticCurveTo(98,-125,114,-145);c.strokeStyle='#70858b';c.lineWidth=8;c.stroke();
        oval(c,114,-145,14,14,color,0,'#35505a');oval(c,110,-150,4,3,'#fff8');c.restore();
      }
    }else{
      if(a.top==='hat'){
        c.save();c.rotate(-.10);oval(c,0,-105,78,13,'#314854',0,'#203943');
        c.beginPath();c.moveTo(-53,-109);c.lineTo(-46,-151);c.quadraticCurveTo(0,-172,46,-151);c.lineTo(53,-109);c.closePath();c.fillStyle=color;c.fill();c.strokeStyle='#314854';c.lineWidth=3;c.stroke();
        shape(c,[[-51,-122],[51,-122],[53,-109],[-53,-109]],'#314854',null);c.restore();
      }
      if(a.bow){
        c.save();c.translate(94,-91);c.rotate(.18);
        shape(c,[[-6,0],[-48,-25],[-51,9],[-35,24],[-5,8]],color);
        shape(c,[[6,0],[48,-25],[51,9],[35,24],[5,8]],color);
        oval(c,0,1,13,12,color,0,'#694d61');c.restore();
      }
    }
    c.restore();
  }
  return {normalize,select,draw,COLORS};
});
