// Menü auf schmalen Bildschirmen auf- und zuklappen.
(function () {
  var knopf = document.querySelector('.menue-knopf');
  var menue = document.getElementById('menue');
  if (!knopf || !menue) return;

  function setzen(offen) {
    menue.classList.toggle('offen', offen);
    knopf.setAttribute('aria-expanded', offen ? 'true' : 'false');
    knopf.setAttribute('aria-label', offen ? 'Menü schließen' : 'Menü öffnen');
  }

  knopf.addEventListener('click', function () {
    setzen(!menue.classList.contains('offen'));
  });

  // Nach einem Klick auf einen Menüpunkt das Menü wieder schließen.
  menue.addEventListener('click', function (e) {
    if (e.target.closest('a')) setzen(false);
  });
})();

// Karten und Überschriften beim Scrollen sanft einblenden.
(function () {
  if (!('IntersectionObserver' in window)) return;
  if (window.matchMedia('(prefers-reduced-motion: reduce)').matches) return;

  var ziele = document.querySelectorAll('.einleitung, .zweispaltig > .text, .karte, .beruf, .zahlen dl > div');
  var beobachter = new IntersectionObserver(function (eintraege) {
    eintraege.forEach(function (e) {
      if (!e.isIntersecting) return;
      var el = e.target;
      el.classList.add('sichtbar');
      beobachter.unobserve(el);
      // Danach die Klassen entfernen, damit der Schimmer beim Darüberfahren wieder greift.
      setTimeout(function () { el.classList.remove('aufdecken', 'sichtbar'); el.style.transitionDelay = ''; }, 1400);
    });
  }, { rootMargin: '0px 0px -8% 0px' });

  ziele.forEach(function (el, i) {
    el.classList.add('aufdecken');
    el.style.transitionDelay = (i % 4) * 80 + 'ms';
    beobachter.observe(el);
  });
})();

// Portal-Effekte: Tiefe beim Scrollen, Fortschrittsbalken, Lichtschein, geneigtes Portal, Zähler.
(function () {
  var ruhig = window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  var feineMaus = window.matchMedia('(pointer: fine)').matches;
  var wurzel = document.documentElement;
  var balken = document.querySelector('.fortschritt');
  var portale = document.querySelectorAll('.portale [data-tiefe]');
  var geplant = false;

  function beimScrollen() {
    geplant = false;
    var y = window.scrollY;
    var max = wurzel.scrollHeight - window.innerHeight;
    if (balken) balken.style.transform = 'scaleX(' + (max > 0 ? y / max : 0) + ')';
    if (!ruhig) {
      portale.forEach(function (p) {
        p.style.transform = 'translate3d(0,' + (-y * parseFloat(p.dataset.tiefe)) + 'px,0)';
      });
    }
  }
  window.addEventListener('scroll', function () {
    if (!geplant) { geplant = true; requestAnimationFrame(beimScrollen); }
  }, { passive: true });
  beimScrollen();

  // Lichtschein folgt der Maus, das große Portal neigt sich leicht.
  if (!ruhig && feineMaus) {
    var schein = document.querySelector('.lichtschein');
    var portal = document.querySelector('.start .portal');
    window.addEventListener('pointermove', function (e) {
      if (schein) {
        schein.style.opacity = '1';
        schein.style.transform = 'translate3d(' + (e.clientX - 300) + 'px,' + (e.clientY - 300) + 'px,0)';
      }
      if (portal) {
        var r = portal.getBoundingClientRect();
        var dx = (e.clientX - (r.left + r.width / 2)) / window.innerWidth;
        var dy = (e.clientY - (r.top + r.height / 2)) / window.innerHeight;
        portal.style.transform = 'translate(' + (dx * 18).toFixed(1) + 'px,' + (dy * 12).toFixed(1) + 'px)';
      }
    }, { passive: true });
  }

  // Zahlen hochzählen, sobald sie sichtbar werden.
  if (!('IntersectionObserver' in window)) return;
  var zahlen = document.querySelectorAll('.zahlen dd');
  var zaehler = new IntersectionObserver(function (eintraege) {
    eintraege.forEach(function (e) {
      if (!e.isIntersecting) return;
      var el = e.target, ziel = parseInt(el.dataset.ziel, 10), start = null;
      zaehler.unobserve(el);
      if (ruhig) { el.textContent = ziel; return; }
      function schritt(t) {
        if (!start) start = t;
        var anteil = Math.min(1, (t - start) / 1600);
        el.textContent = Math.round(ziel * (1 - Math.pow(1 - anteil, 3)));
        if (anteil < 1) requestAnimationFrame(schritt);
      }
      requestAnimationFrame(schritt);
    });
  }, { threshold: 0.6 });
  zahlen.forEach(function (el) {
    el.dataset.ziel = el.textContent.trim();
    zaehler.observe(el);
  });
})();

// Galerie: Bild groß im Leuchtkasten anzeigen.
(function () {
  var kasten = document.querySelector('.leuchtkasten');
  if (!kasten || typeof kasten.showModal !== 'function') return;
  var bild = kasten.querySelector('img'), text = kasten.querySelector('p');
  document.querySelectorAll('.galerie button[data-gross]').forEach(function (knopf) {
    knopf.addEventListener('click', function () {
      var figur = knopf.closest('figure');
      bild.src = knopf.dataset.gross;
      bild.alt = knopf.querySelector('img').alt;
      text.textContent = figur.querySelector('figcaption').textContent;
      kasten.showModal();
    });
  });
  kasten.querySelector('.schliessen').addEventListener('click', function () { kasten.close(); });
  kasten.addEventListener('click', function (e) { if (e.target === kasten) kasten.close(); });
})();
