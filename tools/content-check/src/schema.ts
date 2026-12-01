/**
 * Aufbau aller Spielinhalte. Jeder Ordner in content-data/ hat hier sein Schema.
 * Backend und Importwerkzeug für Unreal verwenden dieselben Schemas.
 */
import { z } from "zod";

export const Id = z
  .string()
  .regex(/^[a-z0-9]+(-[a-z0-9]+)*$/, "IDs nur aus Kleinbuchstaben, Ziffern und Bindestrichen");

/** Jede Datei trägt eine Inhaltsversion (Grundlage für das Chronik-System). */
const Versioned = { id: Id, contentVersion: z.number().int().min(1) };

const LevelRange = z
  .tuple([z.number().int().min(1).max(60), z.number().int().min(1).max(60)])
  .refine(([a, b]) => a <= b, "Stufenbereich: erste Zahl muss <= zweite sein");

export const Role = z.enum(["tank", "healer", "melee", "ranged"]);
export type Role = z.infer<typeof Role>;

export const Faction = z.object({ ...Versioned, name: z.string(), description: z.string() });

export const FactionRelations = z.object({
  ...Versioned,
  relations: z.array(
    z.object({
      a: Id,
      b: Id,
      stance: z.enum(["feindlich", "neutral", "verbuendet"]),
      /** Feindlich heißt nicht stumm: diese Dinge sind trotzdem erlaubt (E13). */
      allow: z.array(z.enum(["chat", "handel", "gruppe", "dungeon", "gilde"])).default([]),
    }),
  ),
});

export const Race = z.object({
  ...Versioned,
  name: z.string(),
  faction: Id,
  startZone: Id,
  classes: z.array(Id).min(1),
  description: z.string(),
});

export const GameClass = z.object({
  ...Versioned,
  name: z.string(),
  resource: z.enum(["wut", "mana", "energie", "fokus"]),
  armor: z.enum(["stoff", "leder", "kette", "platte"]),
  specs: z.array(z.object({ id: Id, name: z.string(), role: Role })).min(1),
});

export const Zone = z.object({
  ...Versioned,
  name: z.string(),
  kind: z.enum(["stadt", "offen", "dungeon", "raid", "schlachtfeld", "housing"]),
  levelRange: LevelRange,
  pvp: z.boolean(),
  description: z.string(),
});

export const StoryChapter = z.object({
  ...Versioned,
  name: z.string(),
  act: z.enum(["prolog", "akt-1", "akt-2", "akt-3", "akt-4"]),
  race: Id.optional(),
  levelRange: LevelRange,
  zones: z.array(Id).min(1),
  /** Hauptquestreihe in Reihenfolge. */
  mainQuests: z.array(Id).min(1),
  climaxDungeon: Id.optional(),
  /** Was der Spieler hier über die große Frage erfährt (Chronik im Questlog). */
  chronicleHint: z.string(),
  summary: z.string(),
  /** Zwischensequenzen mit dem eigenen Charakter (E18). */
  cutscenes: z
    .array(
      z.object({
        id: Id,
        name: z.string(),
        trigger: z.discriminatedUnion("type", [
          z.object({ type: z.literal("quest-angenommen"), quest: Id }),
          z.object({ type: z.literal("quest-abgeschlossen"), quest: Id }),
          z.object({ type: z.literal("boss-besiegt"), dungeon: Id, boss: Id }),
          z.object({ type: z.literal("ort-erreicht"), zone: Id, place: z.string() }),
        ]),
        /** true = ganze Gruppe ist zu sehen (z. B. im Dungeon). */
        group: z.boolean().default(false),
        summary: z.string(),
      }),
    )
    .default([]),
});

export const Npc = z.object({
  ...Versioned,
  name: z.string(),
  title: z.string().optional(),
  zone: Id,
  roles: z.array(z.enum(["questgeber", "haendler", "teleporter", "lehrer", "wirt", "wache", "bewohner"])).min(1),
  description: z.string(),
});

/** Werte laut docs/design/KLASSEN.md, Abschnitt „Werte“. */
export const Stat = z.enum(["staerke", "intellekt", "ausdauer", "wucht", "eile", "standfestigkeit", "willenskraft"]);
export const ArmorType = z.enum(["stoff", "leder", "kette", "platte"]);

const Equipment = z.object({
  slot: z.enum([
    "kopf", "hals", "schultern", "ruecken", "brust", "handgelenke", "haende", "taille", "beine", "fuesse",
    "ring", "schmuck", "haupthand", "nebenhand", "zweihand", "fernkampf",
  ]),
  /** Nur bei Rüstungsteilen aus Stoff/Leder/Kette/Platte. */
  armorType: ArmorType.optional(),
  itemLevel: z.number().int().min(1).max(500),
  requiredLevel: z.number().int().min(1).max(60).default(1),
  /** Leer = alle Klassen. */
  classes: z.array(Id).default([]),
  weapon: z
    .object({
      min: z.number().int().min(1),
      max: z.number().int().min(1),
      /** Sekunden je Angriff. */
      speed: z.number().min(0.5).max(5),
      kind: z.enum(["einhand", "zweihand", "stab", "schild", "nebenhand"]).optional(),
    })
    .optional(),
  armor: z.number().int().min(0).default(0),
  stats: z.partialRecord(Stat, z.number().int().min(1)).default({}),
  /** Besondere Wirkung: Text für Spieler, ID für die Spiellogik. */
  effect: z.object({ id: Id, text: z.string() }).optional(),
  set: Id.optional(),
});

/** Edelstein für die Verbesserung +1 … +10 (VERBESSERUNG.md, E35/E44). */
const Gem = z.object({
  /** Edelsteinart, z. B. "amethyst". */
  family: Id,
  /** 3, 2, 1 = Splitter dieser Stufe, 0 = perfekter Stein. */
  grade: z.number().int().min(0).max(3),
  /** Gegenstandsstufen, für die der Stein passt. */
  itemLevelRange: z
    .tuple([z.number().int().min(1).max(500), z.number().int().min(1).max(500)])
    .refine(([a, b]) => a <= b, "itemLevelRange: erste Zahl muss <= zweite sein"),
  /** Nächsthöhere Stufe beim Verschmelzen. */
  fusesInto: Id.optional(),
  /** Wie viele Stück zu einem der nächsten Stufe verschmelzen. */
  fuseCount: z.number().int().min(2).optional(),
});

export const Item = z.object({
  ...Versioned,
  name: z.string(),
  kind: z.enum(["material", "nahrung", "quest", "ausruestung", "sonstiges"]),
  quality: z.enum(["schlecht", "normal", "gut", "selten", "episch"]).default("normal"),
  stack: z.number().int().min(1).max(1000).default(1),
  /** Verkaufswert beim Händler in Kupfer. */
  vendorPrice: z.number().int().min(0).default(0),
  description: z.string(),
  equipment: Equipment.optional(),
  /** Heroisch-Fassung eines anderen Gegenstands (eigene ID je Fassung). */
  heroicOf: Id.optional(),
  /** Handelsware eines Volkes. */
  tradeGood: z.boolean().optional(),
  /** Händler, die den Gegenstand verkaufen (Quelle für Rezeptzutaten). */
  soldBy: z.array(Id).default([]),
  /** Edelstein für die Verbesserung. */
  gem: Gem.optional(),
  /** Taschenplätze (nur bei Taschen). */
  bagSlots: z.number().int().min(1).optional(),
});

export const ItemSet = z.object({
  ...Versioned,
  name: z.string(),
  pieces: z.array(Id).min(2),
  bonuses: z
    .array(
      z.object({
        count: z.number().int().min(2),
        /** Nur für diese Spezialisierung (leer = alle). */
        spec: Id.optional(),
        effect: z.object({ id: Id, text: z.string() }),
      }),
    )
    .min(1),
});

export const Ability = z.object({
  ...Versioned,
  name: z.string(),
  class: Id,
  /** Spezialisierung oder "beide" für alle der Klasse. */
  spec: Id,
  level: z.number().int().min(1).max(60),
  cost: z.object({ resource: z.enum(["wut", "mana", "funken", "energie", "fokus"]), amount: z.number().min(0) }).optional(),
  /** Sekunden; 0 = sofort. */
  castTime: z.number().min(0).max(10).default(0),
  cooldown: z.number().min(0).max(3600).default(0),
  charges: z.number().int().min(1).max(5).default(1),
  /** Im Laufen wirkbar. */
  movable: z.boolean().default(true),
  requires: z.string().optional(),
  /** Erzeugt eine sichtbare Gefahrenzone (wichtig für Anhänger-NPCs). */
  telegraph: z.boolean().default(false),
  role: z.string().optional(),
  effects: z.string(),
  description: z.string().optional(),
  /** Element-Fassungen derselben Fähigkeit (KLASSEN.md „Vier Rollen in jedem Element“). */
  variants: z
    .partialRecord(
      z.enum(["erde", "feuer", "frost", "natur"]),
      z.object({ name: z.string(), description: z.string().optional(), environment: z.string().optional() }),
    )
    .optional(),
});

export const Creature = z.object({
  ...Versioned,
  name: z.string(),
  levelRange: LevelRange,
  behavior: z.enum(["scheu", "neutral", "revierhaft", "aggressiv"]),
  activity: z.enum(["tag", "nacht", "immer"]).default("immer"),
  pack: z.object({ min: z.number().int().min(1), max: z.number().int().min(1) }).optional(),
  idleActions: z.array(z.string()).default([]),
  loot: z
    .array(
      z.object({
        item: Id,
        chance: z.number().min(0).max(1),
        min: z.number().int().min(1).default(1),
        max: z.number().int().min(1).default(1),
        /** Nur für Spieler mit dieser Quest (Questgegenstand). */
        quest: Id.optional(),
      }),
    )
    .default([]),
  description: z.string(),
});

export const Spawn = z.object({
  ...Versioned,
  zone: Id,
  creature: Id,
  position: z.object({ x: z.number(), y: z.number(), z: z.number() }),
  count: z.number().int().min(1),
  /** Freier Streifradius in Metern um den Erscheinungsort (E15). */
  wanderRadius: z.number().min(0).max(250),
  respawnSeconds: z.number().int().min(10).default(300),
});

export const Recipe = z.object({
  ...Versioned,
  name: z.string(),
  /** Verweis auf professions/ (z. B. kochen, schmied, alchemie). */
  profession: Id,
  skill: z.number().int().min(0).max(300),
  ingredients: z.array(z.object({ item: Id, count: z.number().int().min(1) })).min(1),
  result: z.object({ item: Id, count: z.number().int().min(1) }),
  station: z.string().optional(),
  /** Ab welcher Fertigkeit das Rezept leichter wird (orange → gelb → grün → grau = keine Punkte mehr). */
  skillColors: z.object({ orange: z.number().int(), gelb: z.number().int(), gruen: z.number().int(), grau: z.number().int() }).optional(),
  source: z
    .discriminatedUnion("type", [
      z.object({ type: z.literal("lehrer"), npc: Id }),
      z.object({ type: z.literal("beute"), creature: Id }),
      z.object({ type: z.literal("quest"), quest: Id }),
    ])
    .optional(),
  /** Werkzeuge, die man besitzen muss (werden nicht verbraucht). */
  tools: z.array(Id).default([]),
});

export const Profession = z.object({
  ...Versioned,
  name: z.string(),
  kind: z.enum(["sammeln", "herstellen", "neben"]),
  description: z.string(),
  tiers: z
    .array(
      z.object({
        id: Id,
        name: z.string(),
        skillRange: z.tuple([z.number().int().min(1).max(300), z.number().int().min(1).max(300)]),
        trainer: Id,
        unlockQuest: Id.optional(),
      }),
    )
    .min(1),
});

export const GatheringNode = z.object({
  ...Versioned,
  name: z.string(),
  /** Leer = jeder darf sammeln (z. B. Totholz). */
  profession: Id.optional(),
  skill: z.number().int().min(1).max(300),
  zone: Id,
  yields: z
    .array(z.object({ item: Id, min: z.number().int().min(1).default(1), max: z.number().int().min(1).default(1), chance: z.number().min(0).max(1).default(1) }))
    .min(1),
  respawnSeconds: z.number().int().min(10).default(300),
  count: z.number().int().min(1).default(1),
  positions: z.array(z.object({ x: z.number(), y: z.number(), z: z.number() })).default([]),
});

const Objective = z.discriminatedUnion("type", [
  z.object({ type: z.literal("toeten"), creature: Id, count: z.number().int().min(1) }),
  z.object({ type: z.literal("sammeln"), item: Id, count: z.number().int().min(1) }),
  z.object({ type: z.literal("herstellen"), recipe: Id, count: z.number().int().min(1) }),
  z.object({ type: z.literal("abgeben"), item: Id, count: z.number().int().min(1), npc: Id }),
  z.object({ type: z.literal("sprechen"), npc: Id }),
  z.object({ type: z.literal("erreichen"), zone: Id, place: z.string() }),
  z.object({ type: z.literal("teleportieren"), teleport: Id }),
  z.object({ type: z.literal("dungeon-betreten"), dungeon: Id }),
]);
export type Objective = z.infer<typeof Objective>;

const QuestBase = z.object({
  ...Versioned,
  name: z.string(),
  giver: Id,
  turnIn: Id,
  prerequisites: z.array(Id).default([]),
  /** Mindestens eine dieser Quests muss erledigt sein. */
  prerequisitesAny: z.array(Id).default([]),
  /** Entscheidung: Wer eine dieser Quests annimmt, kann diese hier nicht mehr bekommen (gegenseitig eintragen). */
  exclusiveWith: z.array(Id).default([]),
  objectives: z.array(Objective).min(1),
  rewards: z.object({
    xp: z.number().int().min(0),
    copper: z.number().int().min(0).default(0),
    items: z.array(z.object({ item: Id, count: z.number().int().min(1) })).default([]),
    /** Der Spieler wählt genau einen dieser Gegenstände. */
    choice: z.array(z.object({ item: Id, count: z.number().int().min(1).default(1) })).default([]),
  }),
  text: z.object({ intro: z.string(), done: z.string() }),
});

export const Quest = QuestBase.extend({
  kind: z.enum(["haupt", "neben", "handwerk", "gilde", "ereignis"]),
  chapter: Id,
  level: z.number().int().min(1).max(60),
});

/** Gildenquests (GILDE.md): ohne Kapitel, dafür Gildenstufe, Rhythmus und Gildenruf. */
export const GuildQuest = QuestBase.extend({
  minGuildLevel: z.number().int().min(1).default(1),
  cadence: z.enum(["einmalig", "taeglich", "woechentlich"]),
  levelRange: z.tuple([z.number().int().min(1).max(60), z.number().int().min(1).max(60)]),
  guildReputation: z.number().int().min(0),
});

export const Teleport = z.object({
  ...Versioned,
  name: z.string(),
  npc: Id,
  from: Id,
  to: Id,
  costCopper: z.number().int().min(0),
});

export const Dungeon = z.object({
  ...Versioned,
  name: z.string(),
  zone: Id,
  chapter: Id,
  groupSize: z.object({ min: z.number().int().min(1), max: z.number().int().min(1) }),
  difficulties: z.array(z.enum(["normal", "heroisch", "mythisch"])).min(1),
  bosses: z
    .array(
      z.object({
        id: Id,
        name: z.string(),
        story: z.string(),
        mechanics: z
          .array(
            z.object({
              id: Id,
              name: z.string(),
              /** Ab welchem Schwierigkeitsgrad die Mechanik aktiv ist. */
              from: z.enum(["normal", "heroisch", "mythisch"]),
              /** Gefahrenzone als Daten, damit Anhänger-NPCs später reagieren können. */
              telegraph: z.boolean(),
              description: z.string(),
            }),
          )
          .min(1),
        /** Beuteliste je Schwierigkeitsgrad. */
        loot: z
          .object({
            normal: z.array(Id).default([]),
            heroisch: z.array(Id).default([]),
            mythisch: z.array(Id).default([]),
          })
          .optional(),
        /** Wie viele Gegenstände der Boss fallen lässt. */
        lootCount: z.number().int().min(0).max(10).default(2),
        /** Zusätzliche Beute neben der Ausrüstung, z. B. Splitter und Steine (VERBESSERUNG.md). */
        bonusLoot: z
          .array(
            z.object({
              item: Id,
              chance: z.number().gt(0).max(1),
              min: z.number().int().min(1).default(1),
              max: z.number().int().min(1).default(1),
            }),
          )
          .default([]),
      }),
    )
    .min(1),
});

export const XpTable = z.object({
  ...Versioned,
  /** xpToNext[i] = Erfahrung von Stufe i+1 auf i+2. */
  xpToNext: z.array(z.number().int().min(1)).min(1),
});

const DialogLine = z.object({
  text: z.string().min(1),
  when: z
    .object({
      after: z.array(Id).optional(),
      before: z.array(Id).optional(),
      time: z.enum(["tag", "nacht"]).optional(),
      race: z.array(Id).optional(),
      faction: z.array(Id).optional(),
    })
    .optional(),
});

/** Begrüßungen und Gerüchte je NPC (Format: docs/design/DIALOGE.md). */
export const Dialog = z.object({
  ...Versioned,
  npc: Id,
  greetings: z.array(DialogLine).min(1),
  rumors: z.array(DialogLine).default([]),
});

const Criterion = z.discriminatedUnion("type", [
  z.object({ type: z.literal("quest-abschliessen"), quest: Id }),
  z.object({ type: z.literal("kapitel-abschliessen"), chapter: Id }),
  z.object({ type: z.literal("boss-besiegen"), dungeon: Id, boss: Id, difficulty: z.enum(["normal", "heroisch", "mythisch"]).optional() }),
  z.object({ type: z.literal("kreaturen-toeten"), creature: Id, count: z.number().int().min(1) }),
  z.object({ type: z.literal("gebiet-entdecken"), zone: Id, place: z.string().optional() }),
  z.object({ type: z.literal("herstellen"), recipe: Id, count: z.number().int().min(1) }),
  z.object({ type: z.literal("stufe-erreichen"), level: z.number().int().min(2).max(60) }),
  z.object({ type: z.literal("erfolge"), achievements: z.array(Id).min(1) }),
  z.object({ type: z.literal("gildenstufe-erreichen"), level: z.number().int().min(2) }),
  z.object({ type: z.literal("gildenprojekt-schritt"), project: Id, step: Id }),
  z.object({ type: z.literal("gildendungeon"), count: z.number().int().min(1), difficulty: z.enum(["normal", "heroisch", "mythisch"]).optional() }),
]);
export type Criterion = z.infer<typeof Criterion>;

/** Kriterium für Gildenherausforderungen: wie bei Erfolgen, plus Gruppenbedingungen. */
const GuildCriterion = z.intersection(
  Criterion,
  z.object({
    count: z.number().int().min(1).optional(),
    /** Mindestens so viele Gildenmitglieder müssen beteiligt sein. */
    minGuildMembers: z.number().int().min(1).optional(),
    /** Gäste aus anderen Völkern zählen mit (E13). */
    withGuests: z.boolean().optional(),
  }),
);

export const GuildLevel = z.object({
  ...Versioned,
  level: z.number().int().min(1).max(50),
  /** Gesamter Gildenruf, der für diese Stufe nötig ist. */
  reputation: z.number().int().min(0),
  unlocks: z.array(z.object({ id: Id, text: z.string() })).default([]),
});

export const GuildChallenge = z.object({
  ...Versioned,
  name: z.string(),
  description: z.string(),
  difficulty: z.enum(["leicht", "mittel", "schwer"]),
  cadence: z.enum(["woechentlich", "monatlich"]),
  minGuildLevel: z.number().int().min(1).default(1),
  criteria: z.array(GuildCriterion).min(1),
  guildReputation: z.number().int().min(0),
});

export const GuildProject = z.object({
  ...Versioned,
  name: z.string(),
  description: z.string(),
  steps: z
    .array(
      z.object({
        id: Id,
        name: z.string(),
        minGuildLevel: z.number().int().min(1),
        requirements: z.object({
          items: z.array(z.object({ item: Id, count: z.number().int().min(1) })).default([]),
          criteria: z.array(Criterion).default([]),
        }),
        cutscene: Id.optional(),
        description: z.string().optional(),
      }),
    )
    .min(1),
  reward: z.object({ title: z.string().optional(), item: Id.optional(), unlock: z.string().optional() }).optional(),
});

/**
 * Verbesserung +0 … +10 (settings/verbesserung.json, VERBESSERUNG.md, E35/E44).
 * Chancen in Prozent; je Stufe müssen gelingt + bleibt + alle Rückfälle 100 ergeben.
 */
const Enhancement = z.object({
  maxLevel: z.number().int().min(1).max(20),
  steps: z
    .array(
      z.object({
        /** Stufe vor dem Versuch (0 = +0). */
        from: z.number().int().min(0),
        success: z.number().min(0).max(100),
        stay: z.number().min(0).max(100).default(0),
        /** Rückfälle: auf welche Stufe der Gegenstand fällt und wie wahrscheinlich. */
        fallback: z.array(z.object({ to: z.number().int().min(0), chance: z.number().gt(0).max(100) })).default([]),
      }),
    )
    .min(1),
  /** Bonus auf die Grundwerte in Prozent je Stufe, Index 0 = +1. */
  bonusPercent: z.array(z.number().min(0)).optional(),
  /** Kosten je Versuch als Text, z. B. "itemLevel * zielstufe^2 * 2". */
  costFormula: z.string().optional(),
  /** Welche Edelsteinart zu welcher Spanne von Gegenstandsstufen gehört. */
  gemFamilies: z
    .array(
      z.object({
        family: Id,
        itemLevelRange: z.tuple([z.number().int().min(1).max(500), z.number().int().min(1).max(500)]),
      }),
    )
    .optional(),
});

/** Kleine Einstellungsdateien, z. B. settings/gilde.json mit maxReputationPerMemberWeek. */
export const Settings = z.object({
  ...Versioned,
  values: z.record(z.string(), z.union([z.number(), z.string(), z.boolean()])).default({}),
  enhancement: Enhancement.optional(),
});

/** Erfolge (Auftrag Abschnitt 12). */
export const Achievement = z.object({
  ...Versioned,
  name: z.string(),
  description: z.string(),
  category: z.enum(["story", "quests", "dungeons", "raids", "erkundung", "berufe", "pvp", "gilde", "sammeln"]),
  points: z.number().int().min(0).max(100),
  /** Alle Kriterien müssen erfüllt sein. */
  criteria: z.array(Criterion).min(1),
  hidden: z.boolean().default(false),
  reward: z.object({ title: z.string().optional(), item: Id.optional() }).optional(),
});

/** Ladebildschirm: Tipp oder Weltzitat (LADEBILDSCHIRM.md, E39). */
export const LoadingTip = z.object({
  ...Versioned,
  kind: z.enum(["tipp", "zitat"]),
  text: z.string().min(1),
  /** Erst ab dieser Charakterstufe zeigen. */
  minLevel: z.number().int().min(1).max(60).optional(),
  /** Nur beim Reisen in dieses Gebiet zeigen (leer = überall). */
  zone: Id.optional(),
});

/** Ordnername in content-data/ → Schema. */
export const SCHEMAS = {
  factions: Faction,
  "faction-relations": FactionRelations,
  races: Race,
  classes: GameClass,
  zones: Zone,
  story: StoryChapter,
  npcs: Npc,
  items: Item,
  creatures: Creature,
  spawns: Spawn,
  recipes: Recipe,
  quests: Quest,
  teleports: Teleport,
  dungeons: Dungeon,
  progression: XpTable,
  dialogs: Dialog,
  achievements: Achievement,
  sets: ItemSet,
  abilities: Ability,
  professions: Profession,
  "gathering-nodes": GatheringNode,
  "guild-levels": GuildLevel,
  "guild-quests": GuildQuest,
  "guild-challenges": GuildChallenge,
  "guild-projects": GuildProject,
  settings: Settings,
  "loading-tips": LoadingTip,
} as const;

export type Kind = keyof typeof SCHEMAS;
export type ContentOf<K extends Kind> = z.infer<(typeof SCHEMAS)[K]>;
export type Content = { [K in Kind]: ContentOf<K>[] };
