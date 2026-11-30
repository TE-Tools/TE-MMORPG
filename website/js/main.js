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
