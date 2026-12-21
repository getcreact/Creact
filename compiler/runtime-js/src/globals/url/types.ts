export interface UrlRecord {
  scheme: string;
  username: string;
  password: string;
  host: string | null;
  port: number | null;
  path: string[] | string;
  query: string | null;
  fragment: string | null;
}

export enum ParserState {
  SchemeStart,
  Scheme,
  NoScheme,
  SpecialRelativeOrAuthority,
  PathOrAuthority,
  Relative,
  RelativeSlash,
  SpecialAuthoritySlashes,
  SpecialAuthorityIgnoreSlashes,
  Authority,
  Host,
  Hostname,
  Port,
  File,
  FileSlash,
  FileHost,
  PathStart,
  Path,
  OpaquePath,
  Query,
  Fragment,
}

export type StateOverride = ParserState.SchemeStart | ParserState.Host | ParserState.Hostname | ParserState.Port | ParserState.PathStart | ParserState.Query | ParserState.Fragment;

export enum StepResult {
  Continue,
  Failure,
  Done,
}

export interface UrlParser {
  readonly input: readonly number[];
  readonly url: UrlRecord;
  readonly base: UrlRecord | null;
  readonly override: StateOverride | null;
  state: ParserState;
  pointer: number;
  buffer: string;
  atSignSeen: boolean;
  insideBrackets: boolean;
  passwordTokenSeen: boolean;
}
