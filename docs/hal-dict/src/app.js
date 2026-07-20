/* STM32 HAL 字典 — 应用逻辑（纯原生 JS，无依赖） */
(function () {
  'use strict';

  /* ---------- 数据展平 ---------- */
  // DATA: [{module, title, intro, entries:[...]}, ...]（由 build.py 注入）
  const ALL = [];
  DATA.forEach(function (mod) {
    mod.entries.forEach(function (e) {
      e._module = mod.module;
      e._modTitle = mod.title;
      ALL.push(e);
    });
  });
  const BY_NAME = {};
  ALL.forEach(function (e) { BY_NAME[e.name] = e; });

  /* ---------- 状态 ---------- */
  const state = {
    module: null,      // 当前模块过滤（null = 全部）
    starredOnly: false,
    query: '',
    selected: null,    // 当前选中词条 name
  };

  const STAR_KEY = 'hal-dict-stars-v1';
  let stars = {};
  try { stars = JSON.parse(localStorage.getItem(STAR_KEY) || '{}'); } catch (e) { stars = {}; }
  function saveStars() { localStorage.setItem(STAR_KEY, JSON.stringify(stars)); }

  /* ---------- DOM ---------- */
  const $ = function (id) { return document.getElementById(id); };
  const elModules = $('modules'), elList = $('entry-list'), elDetail = $('detail');
  const elSearch = $('search'), elSearchCount = $('search-count'), elTotal = $('total-count');
  elTotal.textContent = ALL.length;

  function esc(s) {
    return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  }
  function markText(s, q) {
    var t = esc(s);
    if (!q) return t;
    var iq = q.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
    return t.replace(new RegExp('(' + iq + ')', 'gi'), '<mark>$1</mark>');
  }

  /* ---------- C 语法高亮 ---------- */
  var C_RE = /(\/\*[\s\S]*?\*\/|\/\/[^\n]*)|("(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')|(\b\d[\da-fA-FxXbB]*(?:\.\d+)?[uUlLfF]*\b)|(\b[A-Z][A-Z0-9_]{2,}\b)|(\b(?:void|char|short|int|long|unsigned|signed|const|static|volatile|struct|typedef|enum|if|else|for|while|do|switch|case|default|break|continue|return|sizeof)\b)|(\b(?:uint8_t|uint16_t|uint32_t|uint64_t|int8_t|int16_t|int32_t|int64_t|size_t|bool|float|double|HAL_StatusTypeDef|FlagStatus|ITStatus|FunctionalState|GPIO_PinState|\w+_TypeDef|\w+_HandleTypeDef|\w+_InitTypeDef|\w+_ClkInitTypeDef|\w+_OscInitTypeDef)\b)|(\b[A-Za-z_]\w*(?=\s*\())/g;
  function highlightC(code) {
    return esc(code).replace(C_RE, function (m, com, str, num, mac, kw, ty, fn) {
      if (com) return '<span class="tok-com">' + m + '</span>';
      if (str) return '<span class="tok-str">' + m + '</span>';
      if (num) return '<span class="tok-num">' + m + '</span>';
      if (mac) return '<span class="tok-mac">' + m + '</span>';
      if (kw)  return '<span class="tok-kw">'  + m + '</span>';
      if (ty)  return '<span class="tok-type">'+ m + '</span>';
      if (fn)  return '<span class="tok-fn">'  + m + '</span>';
      return m;
    });
  }

  /* ---------- 过滤 ---------- */
  function filtered() {
    var q = state.query.trim().toLowerCase();
    return ALL.filter(function (e) {
      if (state.starredOnly && !stars[e.name]) return false;
      if (state.module && e._module !== state.module) return false;
      if (!q) return true;
      return e.name.toLowerCase().indexOf(q) >= 0 ||
             (e.sig  && e.sig.toLowerCase().indexOf(q)  >= 0) ||
             (e.desc && e.desc.toLowerCase().indexOf(q) >= 0) ||
             (e.cat  && e.cat.toLowerCase().indexOf(q)  >= 0);
    });
  }

  /* ---------- 渲染：模块导航 ---------- */
  function renderModules() {
    var html = '';
    html += '<div class="mod-item' + (!state.module && !state.starredOnly ? ' active' : '') + '" data-mod="">' +
            '<span><span class="mod-name">全部词条</span></span><span class="badge">' + ALL.length + '</span></div>';
    var starCount = ALL.filter(function (e) { return stars[e.name]; }).length;
    html += '<div class="mod-item' + (state.starredOnly ? ' active' : '') + '" data-mod="__star__">' +
            '<span><span class="mod-name">⭐ 我的收藏</span></span><span class="badge">' + starCount + '</span></div>';
    html += '<div class="mod-sep">模块 MODULES</div>';
    DATA.forEach(function (mod) {
      html += '<div class="mod-item' + (state.module === mod.module && !state.starredOnly ? ' active' : '') +
              '" data-mod="' + esc(mod.module) + '">' +
              '<span><span class="mod-name">' + esc(mod.module) + '</span>' +
              '<span class="mod-title">' + esc(mod.title) + '</span></span>' +
              '<span class="badge">' + mod.entries.length + '</span></div>';
    });
    elModules.innerHTML = html;
    Array.prototype.forEach.call(elModules.querySelectorAll('.mod-item'), function (el) {
      el.addEventListener('click', function () {
        var m = el.getAttribute('data-mod');
        if (m === '__star__') { state.starredOnly = true; state.module = null; }
        else { state.starredOnly = false; state.module = m || null; }
        renderModules(); renderList();
      });
    });
  }

  /* ---------- 渲染：词条列表 ---------- */
  function renderList() {
    var items = filtered();
    var q = state.query.trim();
    elSearchCount.textContent = items.length + ' / ' + ALL.length + ' 条';
    if (!items.length) {
      elList.innerHTML = '<div id="list-empty">没有匹配的词条 🤷<br><br><span class="dim">换个关键词试试，例如 GPIO、中断、DMA</span></div>';
      return;
    }
    var html = '';
    items.forEach(function (e) {
      html += '<div class="entry-item' + (state.selected === e.name ? ' active' : '') + '" data-name="' + esc(e.name) + '">' +
              '<div class="ename">' + (stars[e.name] ? '⭐ ' : '') + markText(e.name, q) + '</div>' +
              '<div class="edesc">' + (e.cat ? '<span class="ecat">' + esc(e.cat) + '</span>' : '') +
              markText(e.desc || '', q) + '</div></div>';
    });
    elList.innerHTML = html;
    Array.prototype.forEach.call(elList.querySelectorAll('.entry-item'), function (el) {
      el.addEventListener('click', function () { select(el.getAttribute('data-name'), true); });
    });
  }

  /* ---------- 渲染：详情 ---------- */
  function select(name, pushHash) {
    var e = BY_NAME[name];
    if (!e) return;
    state.selected = name;
    if (pushHash !== false) {
      try { history.replaceState(null, '', '#' + encodeURIComponent(name)); } catch (err) {}
    }
    var html = '';
    html += '<div class="d-head"><div class="d-name">' + esc(e.name) + '</div>' +
            '<div class="star' + (stars[e.name] ? ' on' : '') + '" id="star-btn" title="收藏 / 取消收藏">' +
            (stars[e.name] ? '★' : '☆') + '</div></div>';
    html += '<div class="d-meta">' +
            '<span class="chip" id="meta-mod">' + esc(e._module) + ' · ' + esc(e._modTitle) + '</span>' +
            (e.cat ? '<span class="chip">' + esc(e.cat) + '</span>' : '') + '</div>';

    if (e.sig) {
      html += '<div class="d-section"><div class="d-label">函数签名 SIGNATURE</div>' +
              '<pre class="code">' + highlightC(e.sig + ';') + '</pre></div>';
    }
    html += '<div class="d-section"><div class="d-label">说明 DESCRIPTION</div>' +
            '<div class="d-desc">' + esc(e.desc) + '</div></div>';

    if (e.params && e.params.length) {
      html += '<div class="d-section"><div class="d-label">参数 PARAMETERS</div><table class="params"><tbody>';
      e.params.forEach(function (p) {
        html += '<tr><td>' + esc(p[0]) + '</td><td>' + esc(p[1]) + '</td></tr>';
      });
      html += '</tbody></table></div>';
    }
    if (e.ret) {
      html += '<div class="d-section"><div class="d-label">返回值 RETURN</div>' +
              '<div class="ret-box">' + esc(e.ret) + '</div></div>';
    }
    if (e.ex) {
      html += '<div class="d-section"><div class="d-label">示例 EXAMPLE</div>' +
              '<pre class="code">' + highlightC(e.ex) + '</pre></div>';
    }
    if (e.tip) {
      html += '<div class="d-section tip-box"><div class="d-label">⚠ 易错点 / 技巧</div>' + esc(e.tip) + '</div>';
    }
    if (e.rel && e.rel.length) {
      html += '<div class="d-section"><div class="d-label">相关函数 RELATED</div><div class="rel-chips">';
      e.rel.forEach(function (r) {
        var ok = !!BY_NAME[r];
        html += '<span class="chip' + (ok ? '' : ' missing') + '" data-rel="' + esc(r) + '"' +
                (ok ? '' : ' title="未收录"') + '>' + esc(r) + '</span>';
      });
      html += '</div></div>';
    }
    elDetail.innerHTML = html;
    elDetail.scrollTop = 0;

    $('star-btn').addEventListener('click', function () {
      if (stars[e.name]) delete stars[e.name]; else stars[e.name] = true;
      saveStars(); renderModules(); renderList(); select(e.name, false);
    });
    $('meta-mod').addEventListener('click', function () {
      state.module = e._module; state.starredOnly = false; state.query = ''; elSearch.value = '';
      renderModules(); renderList();
    });
    Array.prototype.forEach.call(elDetail.querySelectorAll('.chip[data-rel]'), function (el) {
      if (el.classList.contains('missing')) return;
      el.addEventListener('click', function () {
        var n = el.getAttribute('data-rel');
        var t = BY_NAME[n];
        if (!t) return;
        // 跳转到相关词条：必要时切换模块/清空搜索让它出现在列表里
        if ((state.module && t._module !== state.module) || state.starredOnly ||
            (state.query && n.toLowerCase().indexOf(state.query.trim().toLowerCase()) < 0)) {
          state.module = null; state.starredOnly = false; state.query = ''; elSearch.value = '';
          renderModules(); renderList();
        }
        select(n, true);
        var li = elList.querySelector('.entry-item[data-name="' + n + '"]');
        if (li) li.scrollIntoView({ block: 'nearest' });
      });
    });
    renderList(); // 刷新列表高亮选中项
  }

  /* ---------- 搜索 ---------- */
  elSearch.addEventListener('input', function () {
    state.query = elSearch.value;
    renderList();
  });
  document.addEventListener('keydown', function (ev) {
    if (ev.key === '/' && document.activeElement !== elSearch) {
      ev.preventDefault(); elSearch.focus(); elSearch.select();
    } else if (ev.key === 'Escape') {
      elSearch.value = ''; state.query = ''; renderList(); elSearch.blur();
    } else if (ev.key === 'Enter' && document.activeElement === elSearch) {
      var first = elList.querySelector('.entry-item');
      if (first) first.click();
    }
  });

  /* ---------- 启动 ---------- */
  renderModules();
  renderList();
  if (location.hash) {
    var n = decodeURIComponent(location.hash.slice(1));
    if (BY_NAME[n]) select(n, false);
  }
})();
