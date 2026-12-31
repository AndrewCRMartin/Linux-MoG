/************************************************************************/
/**

   Program:    MoGLi
   \file       mog_print.c

   \version    V1.1.0
   \date       31.12.26
   \brief      File > Print: the system's print dialog

   \copyright  (c) Prof. Andrew C. R. Martin, 2026
   \author     Prof. Andrew C. R. Martin
   \par
               abYinformatics, Ltd.
   \par
               andrew@bioinf.org.uk
               andrew@abyinformatics.com

**************************************************************************

   This program is not in the public domain. It may only be copied
   according to the conditions laid out in the accompanying COPYING.DOC
   or LICENCE files.

   The code may be modified as required, but any modifications must be
   documented so that the person responsible can be identified.

   The code may not be sold commercially or included as part of a
   commercial product except as described in the COPYING.DOC or LICENCE
   files.

**************************************************************************

   Description:
   ============
   LxPrint() opens GTK's print dialog (GtkPrintUnixDialog: the
   printers, CUPS's and Print to File, copies, and on its Page Setup
   tab the paper and orientation). With Print, MoGLi writes the
   picture as a PDF of the page chosen (src/mogli/plot.c), which goes
   to the printer as it is (GtkPrintJob; a printer that does not take
   PDF is refused with a message). The printer, its settings and the
   page are kept for the next File > Print.

   Under a test script (MOG_GTK_SCRIPT) there is no dialog: the
   printer is Print to File, on A4 paper, portrait, and its file the
   one the script's next "file" gives; the script's output says
   "PRINT: printer -> file".

**************************************************************************

   Usage:
   ======
   For MoGLi (mog_gtk.h): LxPrint().

**************************************************************************

   Revision History:
   =================
-  V1.0.0    28.12.26 Original   By: CLAUDE
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE
-  V1.1.0    31.12.26 newPrintDialog(); a script's "shots" pictures the
                      dialog   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <gtk/gtk.h>
#include <gtk/gtkunixprint.h>

#include "mog_gtk.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_PRINT_TO_FILE "Print to File"   /* GTK's file printer       */
#define LX_PRINT_WAIT    10000000          /* us, to find a printer    */

/************************************************************************/
/* Globals
*/
/* The last File > Print's settings and page, for the next             */
static GtkPrintSettings *sSettings  = NULL;
static GtkPageSetup     *sPageSetup = NULL;

/* A job sent: done, and how (NULL: no error)                          */
typedef struct
{
   int     done;
   GError *error;
} JobState;

/************************************************************************/
/* Prototypes
*/
GtkWindow *LxMainWindow(void);         /* mog_gtk.c: or NULL           */
int        LxScripted(void);            /* mog_gtk.c: under a script   */
char      *LxScriptFile(void);          /* its next "file", or NULL    */
static void jobDone(GtkPrintJob *job, gpointer data,
                    const GError *error);
static gboolean findFilePrinter(GtkPrinter *printer, gpointer data);
static GtkWidget *newPrintDialog(const char *title);
static GtkPrinter *scriptPrinter(GtkPrintSettings **settings,
                                 GtkPageSetup **page);
static GtkPrinter *dialogPrinter(const char *title,
                                 GtkPrintSettings **settings,
                                 GtkPageSetup **page);
static int sendJob(const char *title, GtkPrinter *printer,
                   GtkPrintSettings *settings, GtkPageSetup *page,
                   const char *pdf);

/************************************************************************/
/*>static void jobDone(GtkPrintJob *job, gpointer data,
                       const GError *error)
   ------------------------------------------------------
*//**

   \param[in]     job      The job sent (unused)
   \param[out]    data     Its JobState: done, and the error, if any
   \param[in]     error    NULL if it went

-  28.12.26 Original   By: CLAUDE
*/
static void jobDone(GtkPrintJob *job, gpointer data, const GError *error)
{
   JobState *state = data;

   (void)job;
   state->error = error ? g_error_copy(error) : NULL;
   state->done  = TRUE;
}

/************************************************************************/
/*>static gboolean findFilePrinter(GtkPrinter *printer, gpointer data)
   -------------------------------------------------------------------
*//**

   \param[in]     printer  A printer found
   \param[out]    data     Where to keep it (a GtkPrinter *, a
                           reference) if it is Print to File
   \return                 TRUE (stop looking) once it is found

-  28.12.26 Original   By: CLAUDE
*/
static gboolean findFilePrinter(GtkPrinter *printer, gpointer data)
{
   GtkPrinter **found = data;

   if(*found == NULL &&
      !strcmp(gtk_printer_get_name(printer), LX_PRINT_TO_FILE))
   {
      *found = g_object_ref(printer);
      return(TRUE);
   }
   return(FALSE);
}

/************************************************************************/
/*>static GtkPrinter *scriptPrinter(GtkPrintSettings **settings,
                                    GtkPageSetup **page)
   ----------------------------------------------------------------
*//**

   \param[out]    settings Print to File's settings: the script's next
                           "file", as a PDF
   \param[out]    page     A4, portrait
   \return                 Print to File (a reference); NULL if it is
                           not found, or the script gives no file

-  28.12.26 Original   By: CLAUDE
*/
static GtkPrinter *scriptPrinter(GtkPrintSettings **settings,
                                 GtkPageSetup **page)
{
   GtkPrinter   *printer = NULL;
   GtkPaperSize *paper;
   gint64        until;
   char         *file = LxScriptFile(), *uri;

   if(file == NULL) return(NULL);
   gtk_enumerate_printers(findFilePrinter, &printer, NULL, FALSE);
   until = g_get_monotonic_time() + LX_PRINT_WAIT;
   while(printer == NULL && g_get_monotonic_time() < until)
   {
      g_main_context_iteration(NULL, FALSE);
      g_usleep(1000);
   }
   if(printer == NULL)
   {
      g_free(file);
      return(NULL);
   }
   *settings = gtk_print_settings_new();
   uri = g_filename_to_uri(file, NULL, NULL);
   if(uri == NULL)                         /* relative: as given       */
   {
      char *path = g_canonicalize_filename(file, NULL);
      uri = g_filename_to_uri(path, NULL, NULL);
      g_free(path);
   }
   gtk_print_settings_set(*settings, GTK_PRINT_SETTINGS_OUTPUT_URI, uri);
   gtk_print_settings_set(*settings,
                          GTK_PRINT_SETTINGS_OUTPUT_FILE_FORMAT, "pdf");
   *page = gtk_page_setup_new();
   paper = gtk_paper_size_new(GTK_PAPER_NAME_A4);
   gtk_page_setup_set_paper_size(*page, paper);
   gtk_paper_size_free(paper);
   printf("PRINT: %s -> %s\n", gtk_printer_get_name(printer), file);
   fflush(stdout);
   g_free(uri);
   g_free(file);
   return(printer);
}

/************************************************************************/
/*>static GtkWidget *newPrintDialog(const char *title)
   ---------------------------------------------------
*//**

   \param[in]     title    The dialog's title
   \return                 File > Print's dialog, with the last
                           settings and page, not yet run

-  31.12.26 Original   By: CLAUDE
*/
static GtkWidget *newPrintDialog(const char *title)
{
   GtkWidget  *dialog = gtk_print_unix_dialog_new(title,
                                                  LxMainWindow());

   LxRememberPlace(dialog);                                /* 29.12.26 */
   gtk_print_unix_dialog_set_manual_capabilities(
      GTK_PRINT_UNIX_DIALOG(dialog),
      GTK_PRINT_CAPABILITY_GENERATE_PDF | GTK_PRINT_CAPABILITY_COPIES);
   gtk_print_unix_dialog_set_embed_page_setup(
      GTK_PRINT_UNIX_DIALOG(dialog), TRUE);
   if(sSettings)
   {
      gtk_print_unix_dialog_set_settings(GTK_PRINT_UNIX_DIALOG(dialog),
                                         sSettings);
   }
   if(sPageSetup)
   {
      gtk_print_unix_dialog_set_page_setup(GTK_PRINT_UNIX_DIALOG(dialog),
                                           sPageSetup);
   }
   return(dialog);
}

/************************************************************************/
/*>static GtkPrinter *dialogPrinter(const char *title,
                                    GtkPrintSettings **settings,
                                    GtkPageSetup **page)
   -----------------------------------------------------------------
*//**

   \param[in]     title    The dialog's title
   \param[out]    settings The printer's settings, as the dialog left
                           them (kept for the next)
   \param[out]    page     The page set up (kept for the next)
   \return                 The printer chosen (a reference); NULL if
                           the dialog was cancelled

-  28.12.26 Original   By: CLAUDE
-  31.12.26 newPrintDialog()   By: CLAUDE
*/
static GtkPrinter *dialogPrinter(const char *title,
                                 GtkPrintSettings **settings,
                                 GtkPageSetup **page)
{
   GtkWidget  *dialog = newPrintDialog(title);
   GtkPrinter *printer = NULL;

   if(gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_OK)
   {
      GtkPrintUnixDialog *chosen = GTK_PRINT_UNIX_DIALOG(dialog);

      printer   = gtk_print_unix_dialog_get_selected_printer(chosen);
      if(printer) g_object_ref(printer);
      *settings = gtk_print_unix_dialog_get_settings(chosen);
      *page     = gtk_print_unix_dialog_get_page_setup(chosen);
      g_object_ref(*page);
      if(sSettings)  g_object_unref(sSettings);
      if(sPageSetup) g_object_unref(sPageSetup);
      sSettings  = g_object_ref(*settings);
      sPageSetup = g_object_ref(*page);
   }
   gtk_widget_destroy(dialog);
   return(printer);
}

/************************************************************************/
/*>static int sendJob(const char *title, GtkPrinter *printer,
                      GtkPrintSettings *settings, GtkPageSetup *page,
                      const char *pdf)
   ---------------------------------------------------------------
*//**

   \param[in]     title    The job's name
   \param[in]     printer  The printer
   \param[in]     settings Its settings
   \param[in]     page     The page
   \param[in]     pdf      The PDF file to print
   \return                 TRUE if it went; FALSE if not (a message
                           says why)

   Sends it and waits until it has gone (the file can then go).

-  28.12.26 Original   By: CLAUDE
*/
static int sendJob(const char *title, GtkPrinter *printer,
                   GtkPrintSettings *settings, GtkPageSetup *page,
                   const char *pdf)
{
   GtkPrintJob *job;
   JobState     state = {FALSE, NULL};
   GError      *error = NULL;
   int          ok;

   job = gtk_print_job_new(title, printer, settings, page);

   if(!gtk_print_job_set_source_file(job, pdf, &error))
   {
      state.error = error;
      state.done  = TRUE;
   }
   else
   {
      gtk_print_job_send(job, jobDone, &state, NULL);
      while(!state.done) gtk_main_iteration();
   }
   ok = (state.error == NULL);
   if(!ok)
   {
      lx_message(0, "Unable to print", state.error->message, NULL,
                 NULL);
      g_error_free(state.error);
   }
   g_object_unref(job);
   return(ok);
}

/************************************************************************/
/*>int LxPrint(const char *title, int (*make)(const char *pdf,
               double width, double height, void *data), void *data)
   -----------------------------------------------------------------
*//**

   \param[in]     title    The print dialog's title, and the job's
   \param[in]     make     Writes the picture to the PDF file pdf, on
                           a page width x height points (the paper
                           chosen, as its orientation turns it): TRUE
                           if it did (else it has said why)
   \param[in]     data     For make
   \return                 1: printed (sent to the printer); 0:
                           cancelled; -1: not (a message said why)

-  28.12.26 Original   By: CLAUDE
-  31.12.26 A script's "shots": the dialog pictured   By: CLAUDE
*/
int LxPrint(const char *title,
            int (*make)(const char *pdf, double width, double height,
                        void *data),
            void *data)
{
   GtkPrintSettings *settings = NULL;
   GtkPageSetup     *page     = NULL;
   GtkPrinter       *printer;
   char             *pdf = NULL;
   int               fd, result = -1;

   if(LxShotDialog(NULL, NULL))           /* "shots": its picture only */
   {
      GtkWidget *dialog = newPrintDialog(title);

      LxShotDialog(dialog, title);
      gtk_widget_destroy(dialog);
   }
   printer = LxScripted() ? scriptPrinter(&settings, &page)
                          : dialogPrinter(title, &settings, &page);
   if(printer == NULL)
   {
      if(LxScripted()) printf("PRINT: no printer\n");
      result = LxScripted() ? -1 : 0;
   }
   else if(!gtk_printer_accepts_pdf(printer))
   {
      lx_message(0, "This printer does not take PDF",
                 gtk_printer_get_name(printer), NULL, NULL);
   }
   else if((fd = g_file_open_tmp("mog-print-XXXXXX.pdf", &pdf,
                                 NULL)) < 0)
   {
      lx_message(0, "Unable to print", "no temporary file", NULL, NULL);
   }
   else
   {
      close(fd);
      if(make(pdf,
              gtk_page_setup_get_paper_width(page, GTK_UNIT_POINTS),
              gtk_page_setup_get_paper_height(page, GTK_UNIT_POINTS),
              data))
      {
         result = sendJob(title, printer, settings, page, pdf) ? 1 : -1;
      }
      remove(pdf);
      g_free(pdf);
   }
   if(printer)  g_object_unref(printer);
   if(settings) g_object_unref(settings);
   if(page)     g_object_unref(page);
   return(result);
}
