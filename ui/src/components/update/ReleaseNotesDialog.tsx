import type { AppLatest } from '@openpsapp/contract/app';
import { type RefObject, useEffect, useId, useRef } from 'react';
import { useTranslation } from 'react-i18next';
import { useDate } from '@/hooks/useDate';
import ReleaseNotes from './ReleaseNotes';

export default function ReleaseNotesDialog({
  latest,
  current,
  host,
  opener,
  onClose,
}: {
  latest: AppLatest;
  current: string;
  host: string;
  opener: RefObject<HTMLElement | null>;
  onClose: () => void;
}) {
  const { t } = useTranslation();
  const date = useDate();
  const titleId = useId();
  const dialog = useRef<HTMLDivElement>(null);

  useEffect(() => {
    const close = () => dialog.current?.querySelector<HTMLButtonElement>('[data-close]');
    const returnTo = opener.current;
    close()?.focus();
    const onKey = (e: KeyboardEvent) => {
      if (e.key === 'Escape') onClose();
      if (e.key === 'Tab') {
        e.preventDefault();
        close()?.focus();
      }
    };
    document.addEventListener('keydown', onKey);
    return () => {
      document.removeEventListener('keydown', onKey);
      returnTo?.focus();
    };
  }, [opener, onClose]);

  return (
    <div className="fixed inset-0 z-50 flex items-start justify-center bg-black/80 p-4 sm:pt-16">
      <div
        ref={dialog}
        role="dialog"
        aria-modal="true"
        aria-labelledby={titleId}
        className="flex w-full max-w-4xl max-h-full flex-col rounded-3xl bg-surface border border-line"
      >
        <div className="p-8 pb-5 border-b border-line">
          <h2 id={titleId} className="text-3xl font-bold">
            {t('update.notesTitle', { version: latest.version })}
          </h2>
          <p className="mt-1 text-muted">{t('update.notesMeta', { date: date(latest.publishedAt), current })}</p>
        </div>
        <div className="flex-1 min-h-0 overflow-y-auto px-8 py-6">
          <ReleaseNotes notes={latest.notes} />
        </div>
        <div className="p-8 pt-5 border-t border-line">
          <div className="-m-2 flex flex-wrap items-center justify-between">
            <span className="m-2 text-muted">{t('update.howTo', { page: `${host}/download` })}</span>
            <button
              type="button"
              data-close=""
              onClick={onClose}
              className="m-2 px-8 py-3 rounded-xl font-semibold bg-ink text-surface hover:opacity-90"
            >
              {t('update.close')}
            </button>
          </div>
        </div>
      </div>
    </div>
  );
}
