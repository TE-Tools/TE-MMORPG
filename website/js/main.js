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
