import type { AppLatest } from '@openpsapp/contract/app';
import { formatDate } from '@openpsapp/core';
import { useTranslation } from 'react-i18next';
import { ReleaseNotes } from '@/components/release-notes';
import { Button } from '@/components/ui/button';
import { Dialog, DialogClose, DialogContent, DialogDescription, DialogHeader, DialogTitle } from '@/components/ui/dialog';

export function ReleaseNotesDialog({
  open,
  onOpenChange,
  latest,
  current,
}: {
  open: boolean;
  onOpenChange: (open: boolean) => void;
  latest: AppLatest;
  current: string | null;
}) {
  const { t, i18n } = useTranslation();
  const date = formatDate(latest.publishedAt, i18n.language);
  return (
    <Dialog open={open} onOpenChange={onOpenChange}>
      <DialogContent className="flex max-h-[85dvh] flex-col gap-0 p-0 max-md:top-auto max-md:bottom-0 max-md:max-w-full max-md:translate-y-0 max-md:rounded-b-none">
        <DialogHeader className="border-b border-border p-6 pb-4">
          <DialogTitle>{t('update.notesTitle', { version: latest.version })}</DialogTitle>
          <DialogDescription>
            {current ? t('update.notesMetaCurrent', { date, current }) : t('update.notesMeta', { date })}
          </DialogDescription>
        </DialogHeader>
        <div className="min-h-0 overflow-y-auto px-6 py-4">
          <ReleaseNotes notes={latest.notes} />
        </div>
        <div className="flex flex-wrap items-center justify-between gap-3 border-t border-border p-6 pt-4 max-md:flex-col-reverse max-md:items-stretch">
          <a href={latest.releaseUrl} target="_blank" rel="noreferrer" className="font-medium max-md:text-center">
            {t('update.viewOnGitHub')}
          </a>
          <div className="flex gap-2 max-md:flex-col-reverse">
            <DialogClose render={<Button variant="outline" />}>{t('update.close')}</DialogClose>
            <Button render={<a href={latest.downloadUrl} />} nativeButton={false}>
              {t('update.download', { version: latest.version })}
            </Button>
          </div>
        </div>
      </DialogContent>
    </Dialog>
  );
}
