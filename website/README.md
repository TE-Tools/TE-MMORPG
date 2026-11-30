# Website „Portalis“

Öffentliche Website zum Spiel. Reines HTML, CSS und ein kleines Skript, kein Build-Schritt, 0 €.

- `index.html` – Startseite: Welt, Völker, Elemente, Klassen, Dungeons, Berufe, Gilden, Neuigkeiten
- `impressum.html`, `datenschutz.html` – **Platzhalter, vor der Veröffentlichung ausfüllen**
- `css/style.css` – Farben und Schriften wie Logo und Launcher (Nachtstein, Pfortengold, Elementfarben)
- `js/main.js` – Menü auf dem Handy
- `favicon.svg` – das schwebende Portal
- `fonts/` – Marcellus SC, Spectral, Source Sans 3 als WOFF2 (SIL Open Font License, Lizenzen liegen bei).
  Selbst ausgeliefert, damit keine Besucherdaten an Google gehen. Quelle: Fontsource-Pakete 5.3.

## Ansehen

`index.html` im Browser öffnen. Es braucht keinen Server.

## Arbeitsweise

Die Website liegt im eigenen Ordner `website/` auf dem eigenen Branch `website`.
Wer nur an der Website arbeitet, holt sich nicht das ganze Spiel:

```
git clone --filter=blob:none --no-checkout https://github.com/TE-Tools/TE-MMORPG.git
cd TE-MMORPG
git sparse-checkout set --no-cone /website/
git checkout website
```

## Offen

- Impressum und Datenschutz ausfüllen.
- Hosting: GitHub Pages über `.github/workflows/website-pages.yml` (kostenlos, solange das Repo öffentlich ist).
  Einmalig nötig: Settings → Pages → Source „GitHub Actions“, und unter Settings → Environments →
  `github-pages` den Branch `website` bei den erlaubten Branches eintragen.
- Inhalte stammen aus `content-data/` und `docs/design/` (Stand 29.11.2026) und müssen bei Änderungen nachgezogen werden.
