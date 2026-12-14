// Run with Node and sharp from the repository root, then run tools/build_icons.py.
const fs = require('node:fs');
const sharp = require('sharp');
const slots = Object.keys(require('./lucide/manifest.json').icons);
// Each icon uses a 24-unit grid. A second path provides a translucent inset.
const art = {
  search: 'M17 10a7 7 0 1 1-14 0a7 7 0 1 1 14 0M15 15l6 6',
  filter: 'M2 4h20l-8 9v6l-4 2v-8Z|M3 5h18l-5 5H8Z',
  sort: 'M7 3v18M3 7l4-4 4 4M17 21V3m-4 14 4 4 4-4',
  heart: 'M12 21 3.7 12C-1 5 7 0 12 6c5-6 13-1 8.3 6Z',
  cart: 'M2 3h3l3 12h11l3-9H6M10 20a.85 .85 0 1 1-1.7 0 .85 .85 0 1 1 1.7 0M19 20a.85 .85 0 1 1-1.7 0 .85 .85 0 1 1 1.7 0|M6 7h15l-2 7H8Z',
  settings: 'M3 6h5m4 0h9M3 12h11m4 0h3M3 18h3m4 0h11M8 4h4v4H8zM14 10h4v4h-4zM6 16h4v4H6z',
  refresh: 'M21 4v6h-6M3 20v-6h6M20 9A8.5 8.5 0 0 0 4 8M4 15a8.5 8.5 0 0 0 16 1',
  plus: 'M4 12h16M12 4v16',
  trash: 'M3 6h18M9 3h6M5 6l1 15h12l1-15M10 10v7m4-7v7',
  ammo: 'M3 6h18v14H3zM8 6V3h8v3M3 11h18M12 10v3',
  shield: 'M12 2 3 5v6q0 7 9 11 9-4 9-11V5ZM8 12l3 3 5-6',
  grid: 'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z|M3 3h7v7H3zM14 14h7v7h-7z',
  weight: 'M7 8h10l4 13H3zM15 5a3 3 0 1 1-6 0 3 3 0 1 1 6 0',
  stack: 'M2 7l10-5 10 5-10 5zM2 12l10 5 10-5M2 17l10 5 10-5',
  stock: 'M3 21V8l9-5 9 5v13H3zM7 21V11h10v10M7 16h10',
  caliber: 'M20 12a8 8 0 1 1-16 0 8 8 0 1 1 16 0M12 2v5m0 10v5M2 12h5m10 0h5',
  cargo: 'M2.5 7 12 2l9.5 5v10L12 22l-9.5-5ZM3 7l9 5 9-5M12 12v10M7 5l9 5|M12 12l9-5v10l-9 5Z',
  liquid: 'M12 2Q5 10 5 15a7 7 0 0 0 14 0Q19 10 12 2ZM9 15q0 2 2 3',
  coins: 'M3 7a7 3 0 1 0 14 0 7 3 0 1 0-14 0v10q0 3 7 3M3 12q0 2 5 3M17 7v2M22 16a5 5 0 1 1-10 0 5 5 0 1 1 10 0',
  yield: 'M3 20V4m0 16h18M7 15l5-6 3 3 6-8',
  demand: 'M4 20v-6m5 6V9m6 11V6m5 14V3',
  up: 'M2 18l7-8 5 4 8-10M15 4h7v7',
  down: 'M2 6l7 8 5-4 8 10M15 20h7v-7',
  minus: 'M4 12h16', left:'M15 4l-8 8 8 8',right:'M9 4l8 8-8 8',close:'M5 5l14 14M19 5 5 19',
  preview:'M2 12q10-16 20 0-10 16-20 0ZM15 12a3 3 0 1 1-6 0 3 3 0 1 1 6 0',
  check:'M3 12l6 6L21 5',
  brand:'M2 7 12 2l10 5v10l-10 5-10-5ZM2 7l10 5 10-5M12 12v10M7 10v4m10-4v4|M2 7l10-5 10 5-10 5Z',
  bag:'M5 21V10q0-5 5-5h4q5 0 5 5v11ZM9 5V2h6v3M5 13h14M9 17h6M2 13v6m20-6v6|M5 13h14v8H5Z',
  star:'M12 2l3.1 6.4 7 1-5 5 1.2 7L12 18l-6.3 3.4 1.2-7-5-5 7-1Z',
  orders:'M8 5H4v17h16V5h-4M8 2h8v5H8zM8 12h8m-8 5h5',
  chart:'M3 3v18h18M8 16v-5m6 5V4m6 12V8',
  location:'M21 12a9 9 0 1 1-18 0 9 9 0 1 1 18 0M16 8l-2.5 5.5L8 16l2.5-5.5Z',
  medical:'M2 7h20v14H2zM8 7V3h8v4M9 14h6m-3-3v6|M2 7h20v14H2z',
  food:'M5 4q8-3 14 0v16q-7 3-14 0ZM5 8h14M5 17h14M10 12h4|M5 8h14v9H5Z',
  clothing:'M8 3q4 6 8 0l6 4-2 5-3-1v10H7V11l-3 1-2-5Z|M7 16h10v5H7Z',
  gear:'M3 15Q3 4 12 4t9 11l1 2H11l-2 4H4ZM12 4v5M4 13h12',
  tool:'M21 7a6 6 0 0 1-8 7l-7 7-3-3 7-7a6 6 0 0 1 7-8l-4 4 4 4Z',
  credit:'M2 5h20v14H2zM2 10h20M6 15h4'
};
const groups=slots.map((name,i)=>{
  const [d,fill]=art[name].split('|');
  return '<g id="'+name+'" transform="translate('+i%8*26+' '+Math.floor(i/8)*26+') translate(1 1)">'+
    (fill?'<path fill="white" opacity=".22" stroke="none" d="'+fill+'"/>':'')+
    '<path d="'+d+'"/></g>';
});
const svg='<svg xmlns="http://www.w3.org/2000/svg" width="2048" height="2048" viewBox="0 0 208 208" fill="none" stroke="white" stroke-width="2.15" stroke-linecap="round" stroke-linejoin="round">\n'+groups.join('\n')+'\n</svg>';
sharp(Buffer.from(svg)).resize(1024,1024).png().toFile(__dirname+'/market_icons.png').catch(e=>{console.error(e);process.exitCode=1});
