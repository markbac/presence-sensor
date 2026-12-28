/* Neutralino docs: search, copy buttons, enlarging pictures, and the open heading. The pages work without it. */
(() => {
  const make = (tag, props = {}, ...children) => { const el = Object.assign(document.createElement(tag), props); el.append(...children); return el; };
  const article = document.querySelector('.nt-docs-text');

  /* ── Menu: keep the open page in view ── */
  const nav = document.querySelector('.nt-nav');
  const current = nav?.querySelector('[aria-current="page"]');
  if (current && current.offsetTop > nav.clientHeight * 0.7) nav.scrollTop = current.offsetTop - nav.clientHeight / 2;

  /* ── Code: copy ── */
  article?.querySelectorAll('pre > code').forEach((code) => {
    const button = make('button', { type: 'button', className: 'nt-btn nt-docs-copy', textContent: 'Copy' });
    button.onclick = async () => {
      try { await navigator.clipboard.writeText(code.textContent.trimEnd()); button.textContent = 'Copied'; }
      catch { button.textContent = 'Not copied'; }
      setTimeout(() => { button.textContent = 'Copy'; }, 1500);
    };
    const box = make('div', { className: 'nt-docs-code' });
    code.parentElement.before(box);
    box.append(code.parentElement, button);
  });

  /* ── Anything wider than the page can be scrolled with the keyboard ── */
  const reach = () => document.querySelectorAll('.nt-table-wrap, .nt-docs-code pre, .nt-diagram-art').forEach((el) => {
    if (el.scrollWidth > el.clientWidth) el.tabIndex = 0; else el.removeAttribute('tabindex');
  });
  reach();
  addEventListener('resize', reach);

  /* ── Pictures and diagrams: enlarge ── */
  function enlarge(art, title) {
    const copy = art.cloneNode(true);
    const wide = copy.matches('img') ? art.naturalWidth : (art.querySelector('svg')?.viewBox.baseVal.width || 0) * 1.34;
    copy.classList.add('nt-docs-big');
    copy.style.width = `${Math.max(Math.min(wide, innerWidth * 1.5), 320)}px`;
    const dialog = make('dialog', { className: 'nt-dialog nt-docs-zoom' },
      make('div', { className: 'nt-docs-zoom-head' }, make('strong', { textContent: title || 'Picture' }),
        make('button', { type: 'button', className: 'nt-btn', textContent: 'Close', onclick: () => dialog.close() })),
      make('div', { className: 'nt-docs-zoom-body', tabIndex: 0 }, copy));
    dialog.setAttribute('aria-label', title || 'Picture');
    dialog.addEventListener('close', () => dialog.remove());
    document.body.append(dialog);
    dialog.showModal();
    const body = dialog.lastElementChild;
    body.scrollLeft = (body.scrollWidth - body.clientWidth) / 2;
  }
  article?.querySelectorAll('.nt-diagram-art, img:not(a img):not(.nt-docs-plain)').forEach((art) => {
    const title = art.getAttribute('aria-label') || art.alt || '';
    const button = make('button', { type: 'button', className: 'nt-icon-btn nt-docs-enlarge', title: 'Enlarge' });
    button.setAttribute('aria-label', `Enlarge: ${title || 'picture'}`);
    button.innerHTML = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M14 4h6v6M10 20H4v-6M20 4l-7 7M4 20l7-7"/></svg>';
    button.onclick = () => enlarge(art, title);
    const box = make('span', { className: 'nt-docs-art' });
    art.before(box);
    box.append(art, button);
  });

  /* ── On this page: mark the heading being read ── */
  const links = [...document.querySelectorAll('.nt-docs-toc a')];
  const heads = links.map((a) => document.getElementById(decodeURIComponent(a.hash.slice(1))));
  const mark = () => {
    let at = heads.findLastIndex((h) => h && h.getBoundingClientRect().top < 140);
    if (scrollY + innerHeight >= document.documentElement.scrollHeight - 4) at = heads.length - 1;
    links.forEach((a, i) => { if (i === at) a.setAttribute('aria-current', 'true'); else a.removeAttribute('aria-current'); });
  };
  if (links.length) { addEventListener('scroll', mark, { passive: true }); mark(); }

  /* ── Search ── */
  const dialog = document.getElementById('nt-search');
  if (!dialog) return;
  const input = dialog.querySelector('input');
  const state = document.getElementById('nt-search-state');
  const results = document.getElementById('nt-search-results');
  const base = document.documentElement.dataset.base.replace(/\/?$/, '/');
  let pages = null;
  async function open() {
    if (!dialog.open) dialog.showModal();
    input.select();
    if (pages) return;
    try {
      const reply = await fetch(`${base}search/search_index.json`);
      if (!reply.ok) throw new Error(reply.status);
      const plain = (text) => new DOMParser().parseFromString(text, 'text/html').body.textContent.replace(/\s+/g, ' ').trim();
      pages = (await reply.json()).docs.map((d) => ({ ...d, title: plain(d.title), text: plain(d.text) }));
      const names = new Map(pages.filter((d) => !d.location.includes('#')).map((d) => [d.location, d.title]));
      pages.forEach((d) => { d.page = names.get(d.location.split('#')[0]) || ''; });
      find();
    } catch { state.textContent = 'The search list could not be loaded.'; }
  }
  const escape = (word) => word.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
  function marked(text, words) {
    const parts = text.split(new RegExp(`(${words.map(escape).join('|')})`, 'gi'));
    return parts.map((part, i) => (i % 2 ? make('mark', { textContent: part }) : part));
  }
  const start = (text, at) => (at <= 0 ? 0 : text.indexOf(' ', at) + 1);  // begin at a whole word
  function find() {
    const words = input.value.toLowerCase().split(/\s+/).filter(Boolean);
    results.replaceChildren();
    if (!pages) return;
    if (!words.length) { state.textContent = 'Type a word or two.'; return; }
    const hits = [];
    for (const d of pages) {
      const title = d.title.toLowerCase(), text = d.text.toLowerCase(), page = d.page.toLowerCase();
      if (!words.every((w) => title.includes(w) || text.includes(w) || page.includes(w))) continue;
      if (!words.some((w) => title.includes(w) || text.includes(w))) continue;
      const score = words.reduce((sum, w) => sum + (title.startsWith(w) ? 12 : 0) + (title.includes(w) ? 8 : 0) + (text.includes(w) ? 1 : 0), d.location.includes('#') ? 0 : 2);
      hits.push({ d, score, at: start(text, text.indexOf(words.find((w) => text.includes(w)) || '') - 50) });
    }
    hits.sort((a, b) => b.score - a.score);
    state.textContent = hits.length ? `${hits.length} ${hits.length === 1 ? 'result' : 'results'}${hits.length > 20 ? ', showing the best 20' : ''}` : 'Nothing found.';
    results.append(...hits.slice(0, 20).map(({ d, at }) => {
      const link = make('a', { href: base + d.location },
        make('strong', {}, ...marked(d.title, words)), ...(d.page && d.page !== d.title ? [make('small', { textContent: d.page })] : []),
        make('span', {}, ...marked((at ? '…' : '') + d.text.slice(at, at + 150), words)));
      link.onclick = () => dialog.close();
      return link;
    }));
  }
  document.querySelector('[data-nt-find]').onclick = open;
  dialog.querySelector('[data-nt-close]').onclick = () => dialog.close();
  input.addEventListener('input', find);
  addEventListener('keydown', (e) => {
    const typing = e.target.closest?.('input, textarea, select, [contenteditable]');
    if ((e.key === '/' && !typing && !e.ctrlKey && !e.metaKey && !e.altKey) || (e.key === 'k' && (e.ctrlKey || e.metaKey))) { e.preventDefault(); open(); }
    if (!dialog.open || !['ArrowDown', 'ArrowUp', 'Enter'].includes(e.key)) return;
    const items = [...results.querySelectorAll('a')];
    if (e.key === 'Enter') { if (e.target === input && items[0]) { e.preventDefault(); items[0].click(); } return; }
    if (!items.length) return;
    e.preventDefault();
    const next = items.indexOf(document.activeElement) + (e.key === 'ArrowDown' ? 1 : -1);
    (items[next] || (next < 0 ? input : items.at(-1))).focus();
  });
})();
