import { useState } from 'react';
import { useTranslation } from 'react-i18next';
import Panel from '@/components/ui/Panel';
import type { UpdateStatus } from '@/types/update';

export default function AboutPanel({ status, onToggle }: { status: UpdateStatus; onToggle: (enabled: boolean) => Promise<void> }) {
  const { t } = useTranslation();
  const [busy, setBusy] = useState(false);
  const toggle = () => {
    setBusy(true);
    void onToggle(!status.enabled).finally(() => setBusy(false));
  };
  return (
    <Panel>
      <h2 className="text-xl font-semibold">{t('update.about')}</h2>
      <dl className="mt-4">
        <div className="flex items-center justify-between gap-4 py-3 border-t border-line">
          <dt className="text-muted">{t('update.version')}</dt>
          <dd className="flex items-center gap-3">
            <span className="font-semibold">{status.current}</span>
            {status.available && status.latest ? (
              <span className="px-3 py-1 rounded-lg bg-accent/15 text-accent text-sm font-semibold">
                {t('update.newVersion', { version: status.latest.version })}
              </span>
            ) : status.latest ? (
              <span className="px-3 py-1 rounded-lg bg-emerald-500/15 text-emerald-300 text-sm font-semibold">{t('update.upToDate')}</span>
            ) : null}
          </dd>
        </div>
        <div className="flex items-center justify-between gap-4 py-3 border-t border-line">
          <dt className="text-muted">{t('update.madeBy')}</dt>
          <dd className="font-semibold">marcelorsdd</dd>
        </div>
      </dl>
      {status.available && <p className="pb-3 text-muted">{t('update.aboutDownload', { page: `${status.host}/download` })}</p>}
      <div className="flex items-center justify-between gap-6 pt-3 border-t border-line">
        <span className="min-w-0">
          <span className="block font-semibold">{t('update.check')}</span>
          <span className="block text-muted">{t('update.checkHint', { host: status.host })}</span>
        </span>
        <button
          type="button"
          role="switch"
          aria-checked={status.enabled}
          aria-label={t('update.check')}
          disabled={busy}
          onClick={toggle}
          className={`relative flex-shrink-0 w-16 h-9 rounded-full disabled:opacity-50 ${status.enabled ? 'bg-accent' : 'bg-line'}`}
        >
          <span aria-hidden="true" className={`absolute top-1 w-7 h-7 rounded-full bg-white ${status.enabled ? 'left-8' : 'left-1'}`} />
        </button>
      </div>
    </Panel>
  );
}
