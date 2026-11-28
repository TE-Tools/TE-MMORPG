/**
 * Einfache Anfragebremse im Arbeitsspeicher (gegen Passwort-Raten).
 * Läuft das Backend später in mehreren Kopien, wandert das nach Valkey.
 */
export class RateLimiter {
  private hits = new Map<string, number[]>();

  constructor(private readonly max: number, private readonly windowMs: number, private readonly now = () => Date.now()) {}

  /** true = erlaubt, false = zu viele Versuche. */
  take(key: string): boolean {
    const t = this.now();
    const recent = (this.hits.get(key) ?? []).filter((x) => t - x < this.windowMs);
    if (recent.length >= this.max) {
      this.hits.set(key, recent);
      return false;
    }
    recent.push(t);
    this.hits.set(key, recent);
    return true;
  }
}
