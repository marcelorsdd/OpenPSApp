import { XIcon } from 'lucide-react';
import { useTranslation } from 'react-i18next';
import { useAppLatest } from '@/hooks/use-app-latest';
import { useDevices } from '@/hooks/use-devices';
import { useStoredState } from '@/hooks/use-stored-state';
import { currentDevice } from '../_lib/sync-status';
import { showUpdateBanner, updateStatus } from '../_lib/update-status';

export function UpdateBanner() {
  const { t } = useTranslation();
  const devices = useDevices();
  const latest = useAppLatest();
  const [dismissed, setDismissed] = useStoredState<string | null>('openpsapp.updateDismissed', null);
  const device = currentDevice(devices.data);
  const state = updateStatus(device, latest.data);
  if (!latest.data || !showUpdateBanner(state, latest.data.version, dismissed)) return null;
  const { version, downloadUrl } = latest.data;
  return (
    <div role="status" className="border-b border-primary/40 bg-primary/10">
      <div className="mx-auto flex max-w-page items-center gap-3 px-4 py-2.5 text-sm sm:px-6 lg:px-12">
        <p className="min-w-0 grow">
          {state === 'legacy'
            ? t('update.bannerLegacy', { version })
            : t('update.bannerAvailable', { current: device?.appVersion ?? '', version })}{' '}
          <a href={downloadUrl} className="font-semibold whitespace-nowrap">
            {t('update.download', { version })}
          </a>
        </p>
        <button
          type="button"
          aria-label={t('update.dismiss')}
          onClick={() => setDismissed(version)}
          className="grid size-11 shrink-0 place-items-center rounded-lg text-muted-foreground hover:text-foreground md:size-8"
        >
          <XIcon className="size-4" aria-hidden="true" />
        </button>
      </div>
    </div>
  );
}
