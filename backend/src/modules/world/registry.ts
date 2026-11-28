/**
 * Weltverwaltung (docs/01-Gesamtarchitektur.md, „world“):
 * - Zonenserver melden sich an und schicken regelmäßig einen Herzschlag.
 * - Beim „Welt betreten“ wird der passende Zonenserver gewählt (Ebenen = mehrere Server je Zone).
 * - Einmal-Tickets (60 s) bringen den Spieler sicher auf genau diesen Server.
 *
 * Alles hier ist kurzlebig und liegt im Arbeitsspeicher. Mit mehreren Backend-Kopien wandert es
 * nach Valkey (gleiche Schnittstelle).
 */
import { randomBytes, randomUUID } from "node:crypto";

export const TICKET_TTL_MS = 60_000;
export const HEARTBEAT_TIMEOUT_MS = 15_000;

export interface ZoneServer {
  id: string;
  zone: string;
  address: string;
  port: number;
  capacity: number;
  players: number;
  /** Zusagen für Spieler, die mit Ticket unterwegs sind, aber noch nicht da. */
  reserved: number;
  lastSeen: number;
}

export interface Ticket {
  ticket: string;
  serverId: string;
  characterId: string;
  accountId: string;
  expires: number;
}

export class WorldRegistry {
  private servers = new Map<string, ZoneServer>();
  private tickets = new Map<string, Ticket>();

  constructor(private readonly now: () => number = () => Date.now()) {}

  register(input: { zone: string; address: string; port: number; capacity: number }): ZoneServer {
    const s: ZoneServer = { id: randomUUID(), players: 0, reserved: 0, lastSeen: this.now(), ...input };
    this.servers.set(s.id, s);
    return s;
  }

  heartbeat(serverId: string, players: number): boolean {
    const s = this.servers.get(serverId);
    if (!s) return false;
    s.players = players;
    s.lastSeen = this.now();
    return true;
  }

  unregister(serverId: string): void {
    this.servers.delete(serverId);
  }

  /** Lebende Server einer Zone (ohne Herzschlag seit 15 s gelten sie als ausgefallen). */
  alive(zone?: string): ZoneServer[] {
    const t = this.now();
    for (const [id, s] of this.servers) if (t - s.lastSeen > HEARTBEAT_TIMEOUT_MS) this.servers.delete(id);
    return [...this.servers.values()].filter((s) => zone === undefined || s.zone === zone);
  }

  /**
   * Wählt die Ebene: bevorzugt die, auf der schon Gruppenmitglieder sind (preferServerIds),
   * sonst die vollste Ebene mit freiem Platz – damit sich Spieler nicht auf viele leere Ebenen verteilen.
   */
  pick(zone: string, preferServerIds: string[] = []): ZoneServer | undefined {
    const free = this.alive(zone).filter((s) => s.players + s.reserved < s.capacity);
    const preferred = free.find((s) => preferServerIds.includes(s.id));
    if (preferred) return preferred;
    return free.sort((a, b) => b.players + b.reserved - (a.players + a.reserved))[0];
  }

  issueTicket(server: ZoneServer, accountId: string, characterId: string): Ticket {
    this.sweepTickets();
    const t: Ticket = {
      ticket: randomBytes(24).toString("base64url"),
      serverId: server.id,
      accountId,
      characterId,
      expires: this.now() + TICKET_TTL_MS,
    };
    this.tickets.set(t.ticket, t);
    server.reserved += 1;
    return t;
  }

  /** Löst ein Ticket genau einmal ein – nur auf dem Server, für den es ausgestellt wurde. */
  redeem(ticket: string, serverId: string): Ticket | undefined {
    this.sweepTickets();
    const t = this.tickets.get(ticket);
    if (!t || t.serverId !== serverId) return undefined;
    this.tickets.delete(ticket);
    const s = this.servers.get(serverId);
    if (s) s.reserved = Math.max(0, s.reserved - 1);
    return t;
  }

  private sweepTickets(): void {
    const n = this.now();
    for (const [k, t] of this.tickets) {
      if (t.expires <= n) {
        this.tickets.delete(k);
        const s = this.servers.get(t.serverId);
        if (s) s.reserved = Math.max(0, s.reserved - 1);
      }
    }
  }
}
