import type { AppLatest } from '@openpsapp/contract/app';

export interface UpdateStatus {
  current: string;
  host: string;
  enabled: boolean;
  available: boolean;
  checkedAt: string | null;
  latest: AppLatest | null;
}
