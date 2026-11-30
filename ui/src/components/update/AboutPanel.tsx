import { parseAppVersion } from '@openpsapp/core';
import { useState } from 'react';
import { useTranslation } from 'react-i18next';
import Panel from '@/components/ui/Panel';
import type { UpdateStatus } from '@/types/update';

export default function AboutPanel({ status, onToggle }: { status: UpdateStatus; onToggle: (enabled: boolean) => Promise<UpdateStatus> }) {
  const { t } = useTranslation();
  const [busy, setBusy] = useState(false);
  const [failed, setFailed] = useState(false);
  const [saved, setSaved] = useState<{ from: UpdateStatus; value: UpdateStatus } | null>(null);
  const shown = saved && saved.from === status ? saved.value : status;
  const release = parseAppVersion(shown.current);
  const comparable = release !== null && !release.dev;
  const toggle = () => {
    setBusy(true);
    setFailed(false);
    onToggle(!shown.enabled)
      .then((value) => setSaved({ from: status, value }))
      .catch(() => setFailed(true))
      .finally(() => setBusy(false));
  };
  return (
    <Panel>
      <h2 className="text-xl font-semibold">{t('update.about')}</h2>
      <dl className="mt-4">
        <div className="flex items-center justify-between py-3 border-t border-line">
          <dt className="mr-4 text-muted">{t('update.version')}</dt>
          <dd className="flex items-center">
            <span className="font-semibold">{shown.current}</span>
            {shown.available && shown.latest ? (
              <span className="ml-3 px-3 py-1 rounded-lg whitespace-nowrap bg-accent/15 text-accent text-sm font-semibold">
                {t('update.newVersion', { version: shown.latest.version })}
              </span>
            ) : comparable && shown.enabled && shown.latest ? (
              <span className="ml-3 px-3 py-1 rounded-lg whitespace-nowrap bg-emerald-500/15 text-emerald-300 text-sm font-semibold">
                {t('update.upToDate')}
              </span>
            ) : null}
          </dd>
        </div>
        <div className="flex items-center justify-between py-3 border-t border-line">
          <dt className="mr-4 text-muted">{t('update.madeBy')}</dt>
          <dd className="font-semibold">marcelorsdd</dd>
        </div>
      </dl>
      {shown.available && <p className="pb-3 text-muted">{t('update.aboutDownload', { page: `${shown.host}/download` })}</p>}
      <div className="flex items-center justify-between pt-3 border-t border-line">
        <span className="mr-6 min-w-0">
          <span className="block font-semibold">{t('update.check')}</span>
          <span className="block text-muted">{t('update.checkHint', { host: shown.host })}</span>
        </span>
        <button
          type="button"
          role="switch"
          aria-checked={shown.enabled}
          aria-label={t('update.check')}
          disabled={busy}
          onClick={toggle}
          className={`relative flex-shrink-0 w-16 h-9 rounded-full disabled:opacity-50 ${shown.enabled ? 'bg-accent' : 'bg-line'}`}
        >
          <span aria-hidden="true" className={`absolute top-1 w-7 h-7 rounded-full bg-white ${shown.enabled ? 'left-8' : 'left-1'}`} />
        </button>
      </div>
      {failed && <p className="mt-3 text-danger">{t('update.saveFailed')}</p>}
    </Panel>
  );
}
