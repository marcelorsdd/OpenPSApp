import { useCallback, useRef, useState } from 'react';
import { useTranslation } from 'react-i18next';
import type { UpdateStatus } from '@/types/update';
import ReleaseNotesDialog from './ReleaseNotesDialog';

export default function UpdateBanner({ status }: { status: UpdateStatus | null }) {
  const { t } = useTranslation();
  const [open, setOpen] = useState(false);
  const opener = useRef<HTMLButtonElement>(null);
  const close = useCallback(() => setOpen(false), []);
  if (!status?.available || !status.latest) return null;
  const latest = status.latest;
  return (
    <>
      <section role="status" className="mb-8 rounded-2xl border border-accent/50 bg-accent/10 p-6">
        <div className="-m-2.5 flex flex-wrap items-center">
          <svg viewBox="0 0 24 24" aria-hidden="true" className="m-2.5 hidden sm:block w-10 h-10 flex-shrink-0 text-accent">
            <path
              d="M12 4v11M7.5 10.5L12 15l4.5-4.5M5 20h14"
              fill="none"
              stroke="currentColor"
              strokeWidth="2"
              strokeLinecap="round"
              strokeLinejoin="round"
            />
          </svg>
          <div className="m-2.5 flex-grow basis-56 min-w-0">
            <h2 className="text-xl font-bold">{t('update.available', { version: latest.version })}</h2>
            <p className="mt-1 text-muted">{t('update.youHave', { current: status.current, page: `${status.host}/download` })}</p>
          </div>
          <button
            ref={opener}
            type="button"
            onClick={() => setOpen(true)}
            className="m-2.5 px-6 py-3 rounded-xl font-semibold bg-ink text-surface hover:opacity-90"
          >
            {t('update.seeNotes')}
          </button>
        </div>
      </section>
      {open && <ReleaseNotesDialog latest={latest} current={status.current} host={status.host} opener={opener} onClose={close} />}
    </>
  );
}
