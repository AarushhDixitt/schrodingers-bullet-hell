// ---------- dropdowns and sliders in the game's own style ----------
// Every <select> gets a neon button and list in place of the browser's own (the select stays underneath and still fires 'change').
// Every range slider gets a filled track, kept in step through a CSS variable.
let ddN = 0;
const Dropdowns = {
  list: null, items: [], sel: null, btn: null, hi: 0,
  init() {
    const scan = root => { for (const s of root.querySelectorAll ? root.querySelectorAll('select') : []) this.enhance(s); for (const r of root.querySelectorAll ? root.querySelectorAll('input[type=range]') : []) fillRange(r); };
    scan(document);
    new MutationObserver(ms => { for (const m of ms) for (const n of m.addedNodes) if (n.nodeType === 1) { if (n.tagName === 'SELECT') this.enhance(n); else if (n.tagName === 'INPUT' && n.type === 'range') fillRange(n); else scan(n); } }).observe(document.body, { childList: true, subtree: true });
    document.addEventListener('input', e => { if (e.target.type === 'range') fillRange(e.target); }, true);
    document.addEventListener('pointerdown', e => { if (this.list && !this.list.contains(e.target) && e.target !== this.btn) this.close(); }, true);
    window.addEventListener('resize', () => this.close());
    document.addEventListener('scroll', e => { if (this.list && !this.list.contains(e.target)) this.close(); }, true);
  },
  enhance(sel) {
    if (sel.dataset.dd) return; sel.dataset.dd = '1';
    const wrap = document.createElement('span'); wrap.className = 'dd';
    sel.parentNode.insertBefore(wrap, sel); wrap.append(sel); sel.classList.add('dd-native'); sel.tabIndex = -1;
    const btn = document.createElement('button'); btn.type = 'button'; btn.className = 'dd-btn'; btn.setAttribute('aria-haspopup', 'listbox');
    btn.setAttribute('aria-expanded', 'false'); btn.id = btn.id || 'dd' + (++ddN);
    wrap.append(btn);
    // what a screen reader says: the setting's name, then the current choice
    const name = () => {
      if (sel.getAttribute('aria-label')) return sel.getAttribute('aria-label');
      const lab = sel.id && document.querySelector('label[for="' + sel.id + '"]'); if (lab) return lab.textContent;
      const row = sel.closest('.srow, .row, .bench-row, label'), h = row && row.querySelector('.lab, span:not(.dd), b');
      return h ? (h.firstChild && h.firstChild.nodeType === 3 ? h.firstChild.textContent : h.textContent) : '';
    };
    const label = () => { const o = sel.options[sel.selectedIndex]; btn.textContent = o ? o.textContent : '—'; btn.disabled = sel.disabled; const n = (name() || '').trim(); btn.setAttribute('aria-label', (n ? n + ': ' : '') + (o ? o.textContent : 'none')); };
    label(); sel.addEventListener('change', label);
    new MutationObserver(label).observe(sel, { childList: true, subtree: true, attributes: true });
    btn.addEventListener('click', e => { e.stopPropagation(); if (this.sel === sel) this.close(); else { label(); this.open(sel, btn); } });
    btn.addEventListener('keydown', e => { if (e.key === 'ArrowDown' || e.key === 'ArrowUp') { e.preventDefault(); if (this.sel !== sel) this.open(sel, btn); else this.move(e.key === 'ArrowDown' ? 1 : -1); } });
  },
  open(sel, btn) {
    this.close(); this.sel = sel; this.btn = btn; this.hi = Math.max(0, sel.selectedIndex);
    const ul = document.createElement('ul'); ul.className = 'dd-list'; ul.setAttribute('role', 'listbox'); ul.id = btn.id + '-list';
    ul.setAttribute('aria-label', btn.getAttribute('aria-label') || 'Choices');
    btn.setAttribute('aria-expanded', 'true'); btn.setAttribute('aria-controls', ul.id);
    let group = null; this.items = [];
    [...sel.options].forEach((o, i) => {
      const g = o.parentNode.tagName === 'OPTGROUP' ? o.parentNode.label : ''; // a heading above each group of choices
      if (g !== group) { group = g; if (g) { const h = document.createElement('li'); h.className = 'grp'; h.textContent = g; h.setAttribute('role', 'presentation'); ul.append(h); } }
      const li = document.createElement('li'); li.textContent = o.textContent; li.setAttribute('role', 'option'); li.setAttribute('aria-selected', String(i === sel.selectedIndex)); li.id = ul.id + '-' + i;
      if (o.disabled) { li.className = 'off'; li.setAttribute('aria-disabled', 'true'); } li.addEventListener('pointermove', () => { if (this.hi !== i) this.mark(i); }); li.addEventListener('click', e => { e.stopPropagation(); if (!o.disabled) this.pick(i); });
      ul.append(li); this.items.push(li);
    });
    document.body.append(ul); this.list = ul; btn.classList.add('open');
    const r = btn.getBoundingClientRect(), h = Math.min(ul.scrollHeight, 320), below = innerHeight - r.bottom - 8;
    Object.assign(ul.style, { left: Math.min(r.left, innerWidth - Math.max(r.width, ul.offsetWidth) - 8) + 'px', minWidth: r.width + 'px', maxHeight: '320px', top: (below >= h || below > r.top ? r.bottom + 4 : Math.max(8, r.top - h - 4)) + 'px' });
    this.mark(this.hi); this.items[this.hi] && this.items[this.hi].scrollIntoView({ block: 'nearest' });
    this.keys = e => {
      if (!this.list) return;
      if (e.key === 'ArrowDown' || e.key === 'ArrowUp') { e.preventDefault(); e.stopPropagation(); this.move(e.key === 'ArrowDown' ? 1 : -1); } // one step a press: the button listens too
      else if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); this.pick(this.hi); }
      else if (e.key === 'Escape') { e.preventDefault(); e.stopImmediatePropagation(); this.close(); btn.focus(); }
      else if (e.key === 'Tab') this.close();
    };
    window.addEventListener('keydown', this.keys, true);
  },
  mark(i) { this.hi = i; if (!this.list) return; this.items.forEach((li, j) => li.classList.toggle('hi', j === i)); if (this.btn && this.items[i]) this.btn.setAttribute('aria-activedescendant', this.items[i].id); },
  move(d) { if (!this.list) return; const n = this.items.length; let i = this.hi; for (let k = 0; k < n; k++) { i = (i + d + n) % n; if (!this.items[i].classList.contains('off')) break; } this.mark(i); this.items[i].scrollIntoView({ block: 'nearest' }); },
  pick(i) {
    if (this.sel && this.sel.options[i] && this.sel.options[i].disabled) return;
    const sel = this.sel, btn = this.btn; this.close(); if (!sel) return;
    if (sel.selectedIndex !== i) { sel.selectedIndex = i; sel.dispatchEvent(new Event('input', { bubbles: true })); sel.dispatchEvent(new Event('change', { bubbles: true })); }
    btn.focus();
  },
  close() {
    if (this.list) this.list.remove(); if (this.btn) { this.btn.classList.remove('open'); this.btn.setAttribute('aria-expanded', 'false'); this.btn.removeAttribute('aria-activedescendant'); }
    if (this.keys) window.removeEventListener('keydown', this.keys, true);
    this.list = this.sel = this.keys = null;
  },
};
// the filled part of a slider's track, as a CSS variable
function fillRange(r) { const lo = +r.min || 0, hi = r.max === '' ? 100 : +r.max, f = hi > lo ? ((+r.value - lo) / (hi - lo)) * 100 : 0; r.style.setProperty('--fill', f.toFixed(1) + '%'); }
