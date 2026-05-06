
/*
  Copyright 1992-1993 Sylvain Meunier

  Permission to use, copy, modify and distribute this software and
  its documentation for any purpose is hereby granted without fee,
  provided that the above copyright notice appear in all copies and that
  both that copyright notice and this permission notice appear in
  supporting documentation, and that the name of Sylvain Meunier not be used
  in advertising or publicity pertaining to distribution of the software
  without specific, written prior permission.  Sylvain Meunier makes no
  representations about the suitability of this software for any purpose.
  It is provided "as is" without express or implied warranty.

  Sylvain Meunier disclaims all warranties with regard to this software,
  including all implied warranties of merchantability and fitness, in no
  event shall Sylvain Meunier be liable for any special, indirect or
  consequential damages or any damages whatsoever resulting from loss of use,
  data or profits, whether in an action of contract, negligence or other
  tortious action, arising out of or in connection with the use or performance
  of this software.
*/


#include <stdio.h>

#include <X11/Xlib.h>
#include <X11/StringDefs.h>

#if ( XlibSpecificationRelease == 5 )
#  ifndef _X11R5
#    define _X11R5
#  endif
#endif

#include <X11/Intrinsic.h>
#include <X11/Shell.h>
#include <X11/Xaw/Dialog.h>
/* [ toto */
#ifdef toto
#include <X11/Xaw/Form.h>
#include <X11/Xaw/SmeLine.h>
#include <X11/Xaw/MenuButton.h>
#include <X11/Xaw/SmeBSB.h>
#include <X11/Xaw/Label.h>
#include <X11/Xaw/Box.h>
#include <X11/Xaw/Toggle.h>
#include <X11/Xaw/List.h>
#include <X11/Xaw/Scrollbar.h>
#include <X11/Xaw/SimpleMenu.h>
#include <X11/Xaw/Command.h>
#ifdef _X11R5
#    include <X11/Xaw/Repeater.h>
#endif
#endif
/* ] toto */

#include <X11/Xaw/Text.h>
#include <netinet/in.h>

#include "minitel.h"
#include "modem.h"
#include "win.h"

/*
**	Callback for aide buttons
*/
#ifdef M_USE_PROTOS
void	aide_act(Widget w, char *code, caddr_t data)
#else
void	aide_act(w, code, data)
Widget	w;
char 	*code;
caddr_t	data;
#ifdef M_USE_PROTOS
void aide_act  (Widget w, char *code, caddr_t data)
#else
#endif
#endif
{
XawTextPosition	new_position;
XawTextBlock	search_for;
Widget		aide_text_wt;
char		*pattern;
int		n;
Arg		args[10];

if (!pop_aide_wt) {
  pop_aide_wt=XtCreatePopupShell("win_aide", transientShellWidgetClass,
					     toplevel, NULL, 0);
  n=0;
  XtSetArg(args[n], XtNvalue, "Aide");
  aide_wt=XtCreateManagedWidget("aide_window", dialogWidgetClass,
				     pop_aide_wt, args, n);
  XawDialogAddButton(aide_wt, "aide_cancel",
			      (XtCallbackProc)read_cancel, pop_aide_wt);
  if ((tmp_wt=XtNameToWidget(aide_wt, "value")) != 0) {
      n=0;
      XtSetArg(args[n], XtNtype, XawAsciiFile ); n++;
      /*XtSetArg(args[n], XtNstring, "/usr/local/lib/minitel.aide" ); n++;*/
      XtSetArg(args[n], XtNeditType, XawtextRead ); n++;
      XtSetArg(args[n], XtNresize, XawtextResizeNever ); n++;
      XtSetArg(args[n], XtNscrollHorizontal, XawtextScrollWhenNeeded); n++;
      XtSetArg(args[n], XtNscrollVertical, XawtextScrollWhenNeeded); n++;
      XtSetValues(tmp_wt, args, n);
      }
  }


if (code) pattern=code;
else pattern=read_aide_value;

if (!pattern) {
    show_info(4, "Minitel n'a pas trouvé la référence de l'aide");
    return;
    }

if ((aide_text_wt=XtNameToWidget(aide_wt, "value")) == 0) {
    show_info(4, "Minitel n'a pas trouvé le texte d'aide");
    return;
    }

XtPopup (pop_aide_wt, XtGrabNone);
configure_popup(pop_aide_wt, 1);

search_for.firstPos=0;
search_for.length = strlen(pattern);
search_for.ptr=pattern;
search_for.format=FMT8BIT;

if ((new_position=XawTextSearch(aide_text_wt, XawsdRight, &search_for))
							==XawTextSearchError)
    if ((new_position=XawTextSearch(aide_text_wt, XawsdLeft, &search_for))
							==XawTextSearchError) {
	show_info(4, "Il n'y a pas d'information a ce propos (%s)", pattern);
	return;
	}
XawTextDisableRedisplay(aide_text_wt);
XawTextSetInsertionPoint(aide_text_wt, new_position);
XawTextSetSource(aide_text_wt, XawTextGetSource(aide_text_wt), new_position);

search_for.firstPos=0;
search_for.length = strlen("\n");
search_for.ptr="\n";
search_for.format=FMT8BIT;

if ((new_position=XawTextSearch(aide_text_wt, XawsdLeft, &search_for))
						    ==XawTextSearchError) {
    show_info(4, "Debut de ligne d'information ... introuvable");
    }
else {
    XawTextSetInsertionPoint(aide_text_wt, new_position);
    XawTextSetSource(aide_text_wt, XawTextGetSource(aide_text_wt), new_position);
    }
XawTextEnableRedisplay(aide_text_wt);

}

