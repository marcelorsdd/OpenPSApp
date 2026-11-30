import type { AppLatest } from '@openpsapp/contract/app';
import { useQuery } from '@tanstack/react-query';
import { api } from '@/lib/api';
import { queryKeys } from '@/lib/query-keys';

export function useAppLatest() {
  return useQuery({
    queryKey: queryKeys.appLatest,
    queryFn: () => api<AppLatest>('/app/latest'),
    staleTime: 5 * 60_000,
    retry: false,
  });
}
