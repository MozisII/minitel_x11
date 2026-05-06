!!!!!
!!
!! Fichier de ressources pour Minitel
!!
!! Sylvain Meunier 		(c)1992 S.MEUNIER
!!
!!!!!
Minitel*commandeImpression:	/usr/local/pbm/xwdtopnm %s|/usr/local/pbm/ppmtopgm|/usr/local/pbm/pnmflip -r90|/usr/local/pbm/pnmtops|lpr -h
Minitel*commandeCopieTexte:	/usr/ucb/lpr -h %s

!		connection servers name	
!		Override those defined at compilation time
!
!Minitel*serverName:		bidon.enst.fr bidon2.enst.fr
!

Minitel*font:			8x13
Minitel*fastScroll:		True
Minitel*shapeStyle:		oval
!Minitel*shapeStyle:		rectangle

!	**************************************************
!	If you want to include this part in your .Xdefault
! 	uncoment lines #ifndef ..., #else ..., #endif ....
!	and be sure to dont run xrdb with option -noccp.
!	**************************************************
!
!#ifndef COLOR
!
Minitel*background:		white
Minitel*foreground:		black
!
!#else
!
!	General colors
!
Minitel*background:		#CCC
Minitel*foreground:		black
Minitel*BorderColor:		SeaGreen
Minitel*MenuButton.Background:		ivory3
Minitel*SimpleMenu.Background:		ivory3
Minitel*Command.Background:		ivory3
Minitel*Toggle.Background:		ivory3
Minitel*Repeater.Background:		ivory3
!
!	Aide colors
!
Minitel*aide_button.background:	snow2
Minitel*aide_button.foreground:	#040
Minitel*aide_button.borderColor:	#0a0
!
!	Statuc bar colors
!
!Minitel*status_bar*background:		MidnightBlue
Minitel*status_bar.borderColor:		SlateGrey
!
!	Menu Colors
!
Minitel*menu_telephone*racroche*foreground:	OrangeRed
Minitel*menu_telephone*numerManuel*foreground:	ForestGreen
Minitel*menu_clavier*connexFin*foreground:	OrangeRed
Minitel*menu_clavier*SmeBSB*foreground:	SaddleBrown
!Minitel*menu_clavier*envoi*foreground:	DarkOliveGreen
Minitel*menu_clavier*envoi*foreground:		ForestGreen
Minitel*menu_commandes*quitte*foreground:	OrangeRed
Minitel*menu_commandes*numerote*foreground:	ForestGreen
!
!	Player colors
!
Minitel*rec*foreground:	OrangeRed
Minitel*clear_end_of_file*foreground:	OrangeRed
!
!	Screen color of minitel
!
Minitel*ecran_minitel.background:	black
!
!	Annexe colors
!
!Minitel*annexe*Foreground:			SaddleBrown
!Minitel*annexe.Background:			snow
Minitel*annexe*Command*Foreground			black
Minitel*annexe*Command*Background:		tan
Minitel*annexe*Command*borderColor:		black
Minitel*annexe*envoi_button*background:		LimeGreen
!Minitel*annexe*envoi_button*Foreground:	ForestGreen
Minitel*annexe*connexionFin_button*background:	firebrick
Minitel*annexe*connexionFin_button*foreground:	white
Minitel*annexe*down_button*background:		snow2
Minitel*annexe*up_button*background:		snow2
Minitel*annexe*right_button*background:	snow2
Minitel*annexe*left_button*background:		snow2
Minitel*annexe*return_button*background:	snow2

Minitel*annexe*aide_button.background:		snow2
Minitel*annexe*aide_button.foreground:		#040
Minitel*annexe*aide_button.borderColor:		LimeGreen
!
!#endif
!
!	**************************
!	End of color configuration
!	**************************
!


Minitel*MenuButton.highlightThickness:	1

Minitel*allowShellResize:		True
!

!Minitel*SimpleMenu.translations: #override\n\
!	<EnterWindow>:	highlight() \n\
!	<LeaveWindow>:	unhighlight() \n\
!	<BtnMotion>:	highlight() \n\
!	<BtnUp>:	MenuPopdown() notify() unhighlight()
!

! hack to make popup menu make if modifier one set
!
Minitel*MenuButton.translations: #override\n\
	Lock<BtnDown>:	reset() PopupMenu() \n\
	Mod1<BtnDown>:	reset() PopupMenu() \n\
	Mod2<BtnDown>:	reset() PopupMenu() \n\
	Mod3<BtnDown>:	reset() PopupMenu() \n\
	Mod4<BtnDown>:	reset() PopupMenu() 

!	<EnterWindow>:	highlight()\n\
!	<LeaveWindow>:	reset() \n\
!	<BtnDown>:	reset() PopupMenu() \n\
!
!Minitel*Dialog.Text*translations: #override
!Minitel*pipo.Text*translations: #override\n\
!	<Key>Down:	no-op() \n\
!	<Key>Up:	no-op() \n\
!	Ctrl<Key>M:	no-op() \n\
!	Ctrl<Key>N:	no-op() \n\
!	Ctrl<Key>O:	no-op() \n\
!	Ctrl<Key>Y:	no-op() \n\
!	Ctrl<Key>J:	no-op()

Minitel*Dialog*resizable:	True
Minitel*Dialog*read_valide.Accelerators: #override \n\
	<Key>Return: set() notify() unset()
!
!
!		General Minitel box presentation
!
!Minitel*boitier_minitel.orientation:		horizontal
Minitel*boitier_minitel.orientation:		vertical
Minitel*boitier_minitel.hSpace:		5
Minitel*boitier_minitel.vSpace:		5
!
!		Top menu bar presentation
!
Minitel*menu_bar.borderWidth:		0
Minitel*menu_bar.defaultDistance:	0
!
!
!		Top status bar
!
Minitel*status_bar.borderWidth:		1
Minitel*status_bar.defaultDistance:		2
!
!
!
!		Top menu bar items and submenu informations
!
Minitel*commandes_button.label:		Fichiers
Minitel*commandes_button.borderWidth:		1

Minitel*menu_commandes*blanc*height:	10
Minitel*quitte*label:			Quitte                [Meta-q]
Minitel*lectEnregistr*label:		Lecteur/Enregistreur  [Meta-l]
Minitel*aboutMinitel*label:		A propos de minitel
!
! *menu_clavier*SmeBSB*sensitive:	True
Minitel*menu_clavier*blanc*height:	20
!
!
!		Read input information popup window definitions
!
Minitel*pop_read*allowShellResize:		True
Minitel*pop_read.title:			Entree
Minitel*pop_read.label:			Entree
Minitel*read_info.Text.width:			200
Minitel*read_info*value: 	
Minitel*read_info*value.resize:		width
Minitel*read_info*read_valide*label:		Ok
Minitel*read_info*read_cancel*label:		Annule
Minitel*read_valide*horizDistance:		20
Minitel*read_cancel*fromHoriz: 		read_valide
Minitel*read_cancel*horizDistance:		20
Minitel*read_info*aide_button*fromHoriz: 	read_cancel
Minitel*read_info*aide_button*horizDistance:	20
!
!
!		Informatioon popup window definitions
!
Minitel*pop_inform*allowShellResize:		True
Minitel*pop_inform.label:			Informations
Minitel*pop_inform.title:			Informations
Minitel*information*label*horizDistance:	260
Minitel*information*value*borderWidth:		1
Minitel*information*inform_cancel*label:	OK
Minitel*information*inform_cancel*horizDistance:     40
Minitel*information*aide_button*fromHoriz:	inform_cancel
Minitel*information*aide_button*horizDistance:     40
Minitel*information*Text*wrap:			word
Minitel*information*Text*resize:		both
Minitel*information*Text*width:		600
Minitel*information*Text*height:		100
!
!
!		Log popup window definitions
!
Minitel*pop_log*allowShellResize:		False
Minitel*log_window.label.horizDistance:	180
Minitel*log_window.label:			Fenetre de traces
Minitel*pop_log.label:				Fenetre de traces
Minitel*pop_log.title:				Fenetre de traces
Minitel*log_window*iconName:			Traces
!There must have a value in *log_window.value: 
Minitel*log_window.value:			... \n
Minitel*log_window.value.borderWidth:		1
Minitel*log_window.value.editType:		read
Minitel*log_window.value.displayCaret:		false
Minitel*log_window.value.translations:		#override \n\
	<Key>:		no-op()\n\
	<Btn1Down>:		no-op()\n\
	<Btn2Down>:		no-op()\n\
	<Btn3Down>:		no-op()\n\
	<Btn1Up>:		no-op()\n\
	<Btn2Up>:		no-op()\n\
	<Btn3Up>:		no-op()\n\
	<Motion>:		no-op()
!Minitel*log_window*value.resize:		never
!Minitel*log_window*value.scrollHorizontal:	whenNeeded
!Minitel*log_window*value.scrollVertical:	always
Minitel*log_window.value.useStringInPlace:	false
Minitel*log_window.log_cancel*label:		OK
Minitel*log_window.log_cancel*horizDistance:     40
Minitel*log_window.aide_button*fromHoriz:	log_cancel
Minitel*log_window.aide_button*horizDistance:     40
Minitel*log_window.Text.wrap:			word
Minitel*log_window.Text.resize:		never
Minitel*log_window.Text.width:			600
Minitel*log_window.Text.height:		100
Minitel*log_window.?.resizable:		False
Minitel*log_window.label.top:			ChainTop
Minitel*log_window.label.bottom:		ChainTop
Minitel*log_window.value.top:			ChainTop
Minitel*log_window.value.bottom:		ChainBottom
Minitel*log_window.log_cancel.top:		ChainBottom
Minitel*log_window.log_cancel.bottom:		ChainBottom
!
!
!		User/Password popup window definitions
!
Minitel*pop_pass*allowShellResize:		True
Minitel*pop_pass.title:			Identification
Minitel*pop_pass.label:			Identification
Minitel*pass_info.Text.width:			200
Minitel*pass_info.Text*echo:			False
Minitel*pass_info*value: 	
Minitel*pass_info*value.resize:		width
Minitel*pass_info*pass_valide*label:		Ok
Minitel*pass_valide*horizDistance:		30
Minitel*pass_info.aide_button*fromHoriz:	pass_valide
Minitel*pass_info.aide_button*horizDistance:	30
!
!
! /*
! noms des boutons du clavier minitel 
! Buttons names of minitel's keyboard
! */
!
Minitel*envoi*label: 			ENVOI          [Return]
Minitel*retour*label: 			RETOUR         [PgUp]
Minitel*repetition*label: 		REPETITION     [Insert]
Minitel*guide*label: 			GUIDE          [End]
Minitel*annulation*label: 		ANNULATION     [BackSpace]
Minitel*sommaire*label: 		SOMMAIRE       [Home]
Minitel*correction*label:		CORRECTION     [Delete]
Minitel*suite*label: 			SUITE          [PgDown]/[Tab]
Minitel*connexFin*Label: 		CONNEXION/FIN
!
!
Minitel*ecran_minitel*fromVert:	commandes_button
!
!
! Table de translation (raccourcis claviers)
! Shortcut for keyboard
! 
! /*
! remarque : la touche CONNEXION/FIN n'est pas raccourcie pour eviter les
!	     accidents !
! */
! 
!
! ENVOI  	        Return
! RETOUR		Prior
! REPETITION		Insert
! GUIDE			End
! ANNULATION		BackSpace
! SOMMAIRE		Home
! CORRECTION		Delete
! SUITE			Next         
!
Minitel*ecran_minitel*Accelerators:	#override\n\
	Meta<Key>n:		telephone(M)\n\
	Meta<Key>r:		telephone(R)\n\
	Meta<Key>x:		telephone(X)\n\
	Meta<Key>s:		telephone(S)\n\
	Meta<Key>q:		actionne(Q) \n\
	Meta<Key>l:		actionne(L)\n\
	Meta<Key>v:		fonctions(X)\n\
	Meta<Key>t:		fonctions(TU)\n\
	Meta<Key>w:		pages_dump(w)\n\
	Meta<Key>c:		plus_act(C)\n\
	Meta<Key>b:		plus_act(N)\n\
	Meta<Key>g:		plus_act(G)\n\
	Meta<Key>p:		plus_act(c)\n\
	Meta<Key>a:		plus_act(a)

Minitel*ecran_minitel*translations: #override\n\
	<Key>Multi_key:		press_button("\031") \n\
	<Key>L6:		select-end("CLIPBOARD") \n\
	<Key>L8:		insert-selection("CLIPBOARD") \n\
	<Key>F16:		select-end("CLIPBOARD") \n\
	<Key>F18:		insert-selection("CLIPBOARD") \n\
	:<KeyUp>eacute:		press_button("\031e'") \n\
	<KeyUp>F1:		press_button("\031e'") \n\
	:<KeyUp>ecircumflex:	press_button("\031e^") \n\
	<KeyUp>F2:		press_button("\031e^") \n\
	:<KeyUp>egrave:		press_button("\031e`") \n\
	<KeyUp>F3:		press_button("\031e`") \n\
	:<KeyUp>agrave:		press_button("\031a`") \n\
	<KeyUp>F4:		press_button("\031a`") \n\
	:<KeyUp>ccedilla:	press_button("\031c5") \n\
	<KeyUp>F5:		press_button("\031c5") \n\
	:<KeyUp>acircumflex:	press_button("\031a^") \n\
	<KeyUp>F6:		press_button("\031a^") \n\
	:<KeyUp>icircumflex:	press_button("\031i^") \n\
	<KeyUp>F7:		press_button("\031i^") \n\
	:<KeyUp>ocircumflex:	press_button("\031o^") \n\
	<KeyUp>F8:		press_button("\031o^") \n\
	:<KeyUp>ucircumflex:	press_button("\031u^") \n\
	<KeyUp>F9:		press_button("\031u^") \n\
	:<KeyUp>ugrave:		press_button("\031u`") \n\
	<KeyUp>F10:		press_button("\031u`") \n\
	:<KeyUp>ediaeresis:	press_button("\031e:") \n\
	<KeyUp>F11:		press_button("\031e:") \n\
	:<KeyUp>idiaeresis:	press_button("\031i:") \n\
	<KeyUp>F12:		press_button("\031i:") \n\
	Meta<Key>n:		telephone(M)\n\
	Meta<Key>r:		telephone(R)\n\
	Meta<Key>x:		telephone(X)\n\
	Meta<Key>s:		telephone(S)\n\
	Meta<Key>q:		actionne(Q) \n\
	Meta<Key>l:		actionne(L)\n\
	Meta<Key>v:		fonctions(X)\n\
	Meta<Key>t:		fonctions(TU)\n\
	Meta<Key>w:		pages_dump(w)\n\
	Meta<Key>c:		plus_act(C)\n\
	Meta<Key>b:		plus_act(N)\n\
	Meta<Key>g:		plus_act(G)\n\
	Meta<Key>p:		plus_act(c)\n\
	Meta<Key>a:		plus_act(a) \n\
	:<Key>KP_Decimal:	press_button(\177) \n\
	!Ctrl<Key>Return:	press_button(*\023A) \n\
	!Ctrl<Key>Prior:	press_button(*\023B) \n\
	!Ctrl<Key>F29:		press_button(*\023B) \n\
	!Ctrl<Key>Next:		press_button(*\023H) \n\
	!Ctrl<Key>F35:		press_button(*\023H) \n\
	None<Key>Return:	press_button(\023A) \n\
	None<Key>Prior:		press_button(\023B) \n\
	None<Key>F29:		press_button(\023B) \n\
	<Key>Insert:		press_button(\023C) \n\
	<Key>End:		press_button(\023D) \n\
	<Key>F33:		press_button(\023D) \n\
	<Key>BackSpace:		press_button(\023E) \n\
	<Key>Home:		press_button(\023F) \n\
	<Key>F27:		press_button(\023F) \n\
	<Key>Delete:		press_button(\023G) \n\
	None<Key>Next:		press_button(\023H) \n\
	None<Key>Tab:		press_button(\023H) \n\
	None<Key>F35:		press_button(\023H) \n\
	:<Key>:			press_touche() \n\
        None<Btn1Down>(2):	press_button(\023A) \n\
        None<Btn1Down>(1): 	click_word() \n\
        None<Btn2Down>: 	XawPositionSimpleMenu(menu_clavier) \
				MenuPopup(menu_clavier) \n\
	None<Btn3Down>: 	XawPositionSimpleMenu(menu_clavier) \
				MenuPopup(menu_clavier) \n\
        Shift<Btn1Down>: 	select-start() \n\
        Shift<Btn1Motion>: 	select-adjust() \n\
	Shift<Btn1Up>: 		select-end("PRIMARY") \n\
        Shift<Btn3Down>: 	extend-start() \n\
        Shift<Btn3Motion>: 	select-adjust() \n\
	Shift<Btn3Up>: 		select-end("PRIMARY") \n\
	Shift<Btn2Down>: 	insert-selection("PRIMARY", "CLIPBOARD")

!
!		Cursors key values in C0 mode
!
Minitel*kbdC0: #override\n\
	None<Key>Up:		press_button("\013") \n\
	!Shift<Key>Up:		\n\
	None<Key>Down:		press_button("\012") \n\
	!Shift<Key>Down:	\n\
	None<Key>Right:	press_button("\011") \n\
	!Shift<Key>Right:	\n\
	!Ctrl<Key>Right:	\n\
	None<Key>Left:		press_button("\010") \n\
	!Shift<Key>Left:	\n\
	!Ctrl<Key>Left:		press_button(\177) \n\
	None<Key>KP_Enter:	press_button(\015) \n\
	!Shift<Key>KP_Enter:	press_button(\036) \n\
	!Ctrl<Key>KP_Enter:	press_button(\014) 
!
!		Cursors key values not in C0 mode that is in CSI mode
!
Minitel*kbdNoC0: #override\n\
	None<Key>Up:		press_button(\033[A) \n\
	!Shift<Key>Up:		press_button(\033[M) \n\
	None<Key>Down:		press_button(\033[B) \n\
	!Shift<Key>Down:	press_button(\033[L) \n\
	None<Key>Right:	press_button(\033[C) \n\
	!Shift<Key>Right:	press_button(\033[4h) \n\
	!Ctrl<Key>Right:	press_button(\033[4l) \n\
	None<Key>Left:		press_button(\033[D) \n\
	!Shift<Key>Left:	press_button(\033[P) \n\
	!Ctrl<Key>Left:		press_button(\177) \n\
	None<Key>KP_Enter:	press_button(\015) \n\
	!Shift<Key>KP_Enter:	press_button(\033[H) \n\
	!Ctrl<Key>KP_Enter:	press_button(\033[2J) 
!
!		Cursors key values not in "Clavier etendu"
!
Minitel*kbdNoEtend: #override\n\
	None<Key>Up:		\n\
	!Shift<Key>Up:		\n\
	None<Key>Down:		\n\
	!Shift<Key>Down:	\n\
	None<Key>Right:	\n\
	!Shift<Key>Right:	\n\
	None<Key>Left:		\n\
	!Shift<Key>Left:	\n\
	!Ctrl<Key>Left:		\n\
	None<Key>KP_Enter:	press_button(\015) \n\
	!Shift<Key>KP_Enter:	press_button(\036) \n\
	!Ctrl<Key>KP_Enter:	press_button(\014) 
!
!
!		Fonction button and menu in top menu bar
!
Minitel*fonctions_button.label:		Fonctions
Minitel*fonctions_button.borderWidth:		1
Minitel*fonctions_button*fromHoriz:		pages_button
Minitel*fonctions_button*horizDistance:	10
! *menu_fonctions*SmeBSB*sensitive:	True
Minitel*copieEcranUS.sensitive:	False

Minitel*keyPad*label:			KeyPad
Minitel*clavierEtendu*label:		Clavier etendu
Minitel*minusMajus*label:		Minus/Majus
Minitel*clavierVideot*label:		Clavier videotex
Minitel*clavierC0*label:		Clavier CSI/C0
Minitel*masquageDem*label:		Masquage/Demasquage
Minitel*modePage*label:		Mode page
Minitel*modeRouleau*label:		Mode rouleau
Minitel*copieEcranUS*label:		Copie ecran US
Minitel*copieEcranFR*label:		Copie ecran FR
Minitel*correctErreur*label:		Correction erreurs
Minitel*opposabilite*label:		Opposabilite
Minitel*inhibPrise*label:		Inhibition prise
Minitel*vitesse1200*label:		Vitesse 1200
Minitel*vitesse300*label:		Vitesse 300
Minitel*vitesse4800*label:		Vitesse 4800
Minitel*teleinfoUS*label:		Teleinformatique US  [Meta-t]
Minitel*teleinfoFR*label:		Teleinformatique FR
Minitel*videotex*label:		Videotex             [Meta-v]
Minitel*mixte*label:			Mixte
Minitel*padX3*label:			PAD-X3
Minitel*echo*label:			Echo local
!
!
!		Telephone button and menu in top menu bar
!
Minitel*telephone_button.label:		Telephone
Minitel*telephone_button.borderWidth:		1
Minitel*telephone_button*fromHoriz:		fonctions_button
Minitel*telephone_button*horizDistance:	10
Minitel*numerManuel*label:		Numerotation telephonique  [Meta-n]
Minitel*numerX25*label:		Numerotation X25           [Meta-x]
Minitel*racroche*label:		Raccrocher                 [Meta-r]
Minitel*visuTelech*label:		Visualiser telechargement
Minitel*numerTelech*label:		Numeroter telechargement
Minitel*numerRepertoire*label:		Numeroter Repertoire
Minitel*appelService*label:		Appeler un service         [Meta-s]
!
!
!		Recorder/player popup window
!
Minitel*pop_player.label:	Lecteur/Enregistreur
Minitel*pop_player.title:	Lecteur/Enregistreur
Minitel*pop_player*iconName:	Lecteur
!
Minitel*player*vertDistance:		10
!
Minitel*load_player*label:		Lire un fichier
Minitel*new_player*label:		Creer un fichier
Minitel*close_player*label:		Fermer le fichier
Minitel*stop_at_page*label:		Pause a la page
Minitel*file_name*borderWidth:		0
Minitel*file_name*resize:		False
Minitel*file_name*justify:		left
Minitel*file_name*width:		450
Minitel*counter_player*borderWidth:	0
Minitel*counter_player*resize:		False
Minitel*counter_player*justify:	right
Minitel*counter_player*width:		55

Minitel*speed_legend*vertDistance:	20
Minitel*speed_legend*borderWidth:	0
!Minitel*speed_legend*resize:		False
Minitel*speed_legend*justify:		center
Minitel*speed_legend*label:		Min  <-  Vitesse  ->  Max
Minitel*speed_legend*fromVert:		marker_player
Minitel*speed_legend*fromHoriz:	step
Minitel*speed_legend*width:		240
Minitel*speed_legend*horizDistance:	40

Minitel*clear_end_of_file*label:	Effacer la fin du fichier
Minitel*quit_player*label:		Quitte
!
Minitel*speed_index*vertDistance:	0
Minitel*player*speed_index*length:	240
Minitel*player*speed_index*orientation: horizontal
Minitel*speed_index*fromVert:		speed_legend
Minitel*speed_index*fromHoriz:		step
Minitel*speed_index*shown:		0.1
Minitel*speed_index*horizDistance:	40
!
Minitel*player*Repeater*repeatDelay:		100
Minitel*player*Repeater*minimumDelay:		1
Minitel*player*step*repeatDelay:		100
Minitel*player*step*Accelerators:	#override\n\
	<KeyDown>space:		set()start()\n\
	<KeyUp>space:		stop()unset()
Minitel*player*step*minimumDelay:		5
Minitel*player*play*translations: #override\n\
	<BtnDown>,<BtnUp>:	set()notify()
Minitel*player*play*Accelerators:	#override\n\
	<Key>P:			set()notify()
Minitel*player*rec*translations: #override\n\
	<BtnDown>,<BtnUp>:	set()notify()
Minitel*player*stop*translations: #override\n\
	<BtnDown>,<BtnUp>:	set()notify()
Minitel*player*stop*Accelerators:	#override\n\
	<Key>S:		set()notify()
Minitel*Repeater*flash:	True
Minitel*player*marker_player*length:		550
Minitel*player*marker_player*orientation:	horizontal
!
Minitel*load_player*Accelerators:	#override\n\
	<Key>L:		set()notify()unset()
Minitel*new_player*fromHoriz:		load_player
Minitel*new_player*Accelerators:	#override\n\
	<Key>C:		set()notify() unset()
Minitel*close_player*fromHoriz:	new_player
Minitel*close_player*Accelerators:	#override\n\
	<Key>F:		set()notify() unset()
Minitel*quit_player*fromHoriz:		close_player
Minitel*quit_player*Accelerators:	#override\n\
	<Key>Q:		set()notify() unset()\n\
	<Key>Escape:		set()notify() unset()
Minitel*quit_player*horizDistance:	20
Minitel*player.aide_button*fromHoriz:	quit_player
Minitel*player.aide_button*horizDistance:	20
!
Minitel*file_name*fromVert:	load_player
Minitel*counter_player*fromVert:	load_player
Minitel*counter_player*fromHoriz:	file_name
Minitel*counter_player*horizDistance:	10
Minitel*stop_at_page*fromVert:	file_name
Minitel*stop_at_page*Accelerators:	#override\n\
	<Key>A:		toggle()notify()
Minitel*marker_player*fromVert:stop_at_page
Minitel*fullrew*fromVert:	marker_player
Minitel*fullrew*borderWidth:	2
Minitel*fullrew*Accelerators:	#override\n\
	Ctrl<Key>Left:	set()notify() unset()
Minitel*rew*fromHoriz:		fullrew
Minitel*rew*fromVert:		marker_player
Minitel*rew*borderWidth:	2
Minitel*rew*Accelerators:	#override\n\
	~Ctrl<KeyDown>Left:		set()start()\n\
	~Ctrl<KeyUp>Left:		stop()unset()
Minitel*play*fromHoriz:	rew
Minitel*play*fromVert:		marker_player
Minitel*play*borderWidth:	2
Minitel*rec*fromHoriz:		play
Minitel*rec*fromVert:		marker_player
Minitel*rec*borderWidth:	2
Minitel*stop*fromHoriz:	rec
Minitel*stop*fromVert	:	marker_player
Minitel*stop*borderWidth:	2
Minitel*ff*fromHoriz:		stop
Minitel*ff*fromVert:		marker_player
Minitel*ff*borderWidth:	2
Minitel*ff*Accelerators:	#override\n\
	~Ctrl<KeyDown>Right:		set()start()\n\
	~Ctrl<KeyUp>Right:		stop()unset()
Minitel*fullff*fromHoriz:	ff
Minitel*fullff*fromVert:	marker_player
Minitel*fullff*borderWidth:	2
Minitel*fullff*Accelerators:	#override\n\
	Ctrl<Key>Right:		set()notify()unset()
Minitel*step*fromHoriz:	fullff
Minitel*step*horizDistance:	20
Minitel*step*fromVert:	marker_player
Minitel*step*borderWidth:	2
Minitel*clear_end_of_file*fromVert:	fullrew

!
!
!		Page button and menu in top menu bar
!
Minitel*pages_button.label:		Pages
Minitel*pages_button.borderWidth:	1
Minitel*pages_button*fromHoriz:	commandes_button
Minitel*pages_button*horizDistance:	10
Minitel*readPage*label:		Lire une page
Minitel*writePage*label:		Sauve la page        [Meta-w]
Minitel*copiePage*label:		Imprime ecran
Minitel*copieTexte*label:		Imprime ecran en texte

!
!
!		Confimation popup window definitions
!
Minitel*pop_confirm.title:			Confirmation
Minitel*pop_confirm.label:			Confirmation
Minitel*confirm*value*borderWidth:		0
Minitel*confirm*maximumLength:			400
Minitel*confirm*Text*width:			400
Minitel*confirm*confirm_valide*label:		Ok
Minitel*confirm*confirm_cancel*label:		Annule
Minitel*confirm*confirm_cancel*horizDistance:	20
Minitel*confirm*confirm_cancel*fromHoriz:	confirm_valide
Minitel*confirm*aide_button*horizDistance:	20
Minitel*confirm*aide_button*fromHoriz:		confirm_cancel
!
!
!		Top menu bar timer
!
Minitel*timer_wt.borderWidth:		0
Minitel*timer_wt*fromHoriz:		telephone_button
Minitel*timer_wt*horizDistance:	15
!
!
!		Config button and menu of top menu bar
!
Minitel*plus_button.label:		Config
Minitel*plus_button.borderWidth:	1
Minitel*plus_button*fromHoriz:		telephone_button
Minitel*plus_button*horizDistance:	90
Minitel*controlPanel*label:		Panneau de controle[Meta-p]
Minitel*fastScroll*label:		Scrolling rapide
Minitel*annexeButton*label:		Boutons annexes    [Meta-a]
Minitel*dithering*label:		Dithering
Minitel*niveauxGris*label:		Niveaux de gris    [Meta-g]
Minitel*couleur*label:			Couleur            [Meta-c]
Minitel*noirEtBlanc*label:		Noir et blanc      [Meta-b]
!
!
!		Service popup window definitions
!
Minitel*pop_service.allowShellResize:	True
Minitel*pop_service.label:	Liste des services
Minitel*pop_service.title:	Liste des services
Minitel*pop_service.iconName:	Services
!Minitel*pop_service.width:		200
!Minitel*pop_service.height:		20
!
Minitel*service.orientation:		vertical
Minitel*service.hSpace:		3
Minitel*service.vSpace:		3
!Minitel*service.quit_service.top:		ChainTop
!Minitel*service.quit_service.bottom:		ChainTop
!Minitel*service.quit_service.left:		ChainLeft
!Minitel*service.quit_service.right:		ChainLeft
Minitel*service.?.top:			ChainTop
Minitel*service.?.bottom:		ChainTop
Minitel*service.?.left:		ChainLeft
Minitel*service.?.right:		ChainLeft
!
Minitel*quit_service.label:		Quitte
!Minitel*service_view.allowHoriz:	True
!Minitel*service_view.allowVert:	True
!Minitel*service_view.resizable:	False
!Minitel*service_view.width:		200
!Minitel*service_view.height:		50
!
!
Minitel*service.vertDistance:		10
!Minitel*quit_service.horizDistance:	40
!Minitel*service_view.fromVert:		quit_service
!Minitel*service_view.?.width:	50
!Minitel*service_view.?.height:	20
Minitel*recheche_en_cours.label:	Recherche des services en cours
Minitel*pas_de_service.label:		Pas de service disponible
!
!
!	Control panel
!
!
Minitel*pop_control*allowShellResize:		True
Minitel*pop_control.title:			Panneau de controle
Minitel*pop_control.label:			Panneau de controle
Minitel*pop_control*iconName:			Controle
!
Minitel*control_panel*resizable:		True
Minitel*control_panel*left:			ChainLeft
Minitel*control_panel*right:			ChainLeft
Minitel*control_panel*top:			ChainTop
Minitel*control_panel*bottom:			ChainTop
Minitel*control_panel*Toggle*horizDistance:	5
Minitel*control_panel*Text*horizDistance:	100
Minitel*control_panel*vertDistance:		10
!
Minitel*load_control*label:		Lire
Minitel*load_control*Accelerators:	#override\n\
	<Key>L:		set()notify()unset()
Minitel*save_control*label:		Sauver
Minitel*save_control*Accelerators:	#override\n\
	<Key>S:		set()notify()unset()
Minitel*quit_control*label:		Quitte
Minitel*quit_control*Accelerators:	#override\n\
	<Key>Q:		set()notify()unset()\n\
	<Key>Escape:	set()notify()unset()
!
Minitel*control_panel*Label.borderWidth:	0
!
Minitel*control_panel*Text*width:		10
Minitel*control_panel*Text*horizDistance:	255
Minitel*control_panel*Text*wrap:		never
Minitel*control_panel*Text*resize:		width
Minitel*control_panel*Text*editType:		edit
Minitel*control_panel*Text*displayCaret:	False
Minitel*control_panel*Text*translations: #override\n\
	Ctrl<Key>M:	no-op() \n\
	Ctrl<Key>N:	no-op() \n\
	Ctrl<Key>O:	no-op() \n\
	Ctrl<Key>Y:	no-op() \n\
	Ctrl<Key>J:	no-op() \n\
	<Key>Return:	no-op() \n\
	<Key>Linefeed:	no-op() \n\
	<Key>Down:	no-op() \n\
	<Key>Up:	no-op() \n\
	<FocusIn>:	display-caret(on) \n\
	<FocusOut>:	display-caret(off) \n\
	<Enter>:	get_focus(control_panel) 

!	<Btn1Down>:	get_focus(control_panel) select-start()
!	<Enter>:	get_focus(control_panel) \n\
!	<Leave>:	get_focus(control_panel)
!	<Enter>:	display-caret(on) \n\
!	<Leave>:	display-caret(off)
!
!
!
Minitel*load_control*horizDistance:	30
Minitel*save_control*horizDistance:	30
Minitel*save_control*fromHoriz:	load_control
Minitel*quit_control*horizDistance:	30
Minitel*quit_control*fromHoriz:	save_control
Minitel*control_panel.aide_button*horizDistance:	30
Minitel*control_panel.aide_button*fromHoriz:	quit_control
!
!Minitel*control_panel*Toggle.shapeStyle:	rectangle
Minitel*control_panel*Toggle*borderWidth:	2
Minitel*control_panel*Toggle*highlightThickness:	0
Minitel*control_panel*Toggle*internalHeight:	0
Minitel*control_panel*Toggle*internalWidth:	0
!
Minitel*clav_etend_label*vertDistance:		10
Minitel*clav_etend_label*fromVert:		load_control
Minitel*clav_etend_val*vertDistance:		10
Minitel*clav_etend_val*fromVert:		load_control
!
!
!
Minitel*control_panel*replay_speed_val*editType:	edit
Minitel*control_panel*replay_speed_val.translations: #override \n\
	<Key>:		beginning-of-line()kill-to-end-of-line()insert-char()\n\
	<FocusIn>:	display-caret(on) \n\
	<FocusOut>:	display-caret(off) \n\
	<Enter>:	get_focus(control_panel) 

!	<Enter>:	display-caret(on) \n\
!	<Leave>:	display-caret(off)
Minitel*control_panel*rom_val*editType:		edit
Minitel*control_panel*ram1_val*editType:		edit
Minitel*control_panel*ram2_val*editType:		edit
Minitel*control_panel*server_val*editType:		edit
Minitel*control_panel*server_val.translations: #override \n\
	<Key>Return:	control_act(R) \n\
	Ctrl<Key>M:	no-op() \n\
	Ctrl<Key>N:	no-op() \n\
	Ctrl<Key>O:	no-op() \n\
	Ctrl<Key>Y:	no-op() \n\
	Ctrl<Key>J:	no-op() \n\
	<Key>Linefeed:	no-op() \n\
	<Key>Down:	no-op() \n\
	<Key>Up:	no-op() \n\
	<FocusIn>:	display-caret(on) \n\
	<FocusOut>:	display-caret(off) \n\
	<Enter>:	get_focus(control_panel) 
Minitel*control_panel*user_val*editType:		edit
Minitel*control_panel*user_val.translations: #override \n\
	<Key>:		beginning-of-line()kill-to-end-of-line()insert-char()\n\
	<FocusIn>:	display-caret(on) \n\
	<FocusOut>:	display-caret(off) \n\
	<Enter>:	get_focus(control_panel) 

!	<Enter>:	display-caret(on) \n\
!	<Leave>:	display-caret(off) 

Minitel*control_panel*init_str_val*editType:		edit
Minitel*control_panel*init_str_val.translations: #override \n\
	<Key>Right:	forward-character() \n\
	<Key>Left:	backward-character() \n\
	<Key>Down:	no-op() \n\
	<Key>Up:	no-op() \n\
	<Key>:		beginning-of-line()kill-to-end-of-line()insert-char()\n\
	<FocusIn>:	display-caret(on) \n\
	<FocusOut>:	display-caret(off) \n\
	<Enter>:	get_focus(control_panel)

!	<Enter>:	display-caret(on) \n\
!	<Leave>:	display-caret(off)
Minitel*control_panel*init_str_val*editType:		edit
Minitel*control_panel*init_str_val.translations: #override \n\
	<Key>Right:	forward-character() \n\
	<Key>Left:	backward-character() \n\
	<Key>Down:	no-op() \n\
	<Key>Up:	no-op() \n\
	<Key>Delete:	delete-previous-character() \n\
	<Key>BackSpace:	delete-previous-character() \n\
	<Key>Linefeed:	no-op() \n\
	Ctrl<Key>J:	no-op() \n\
	<Key>:		insert-char() \n\
	<Btn1Down>:	select-start()\n\
	<Btn1Motion>:	extend-adjust() \n\
	<Btn1Up>:	extend-end(PRIMARY,CLIPBOARD,BUFFER0) \n\
	<Btn2Down>:	insert-selection(PRIMARY,CLIPBOARD,BUFFER0) \n\
	<Btn3Down>:	extend-start() \n\
	<Btn3Motion>:	extend-adjust() \n\
	<Btn3Up>:	extend-end(PRIMARY,CLIPBOARD,BUFFER0) \n\
	<FocusIn>:	display-caret(on) \n\
	<FocusOut>:	display-caret(off) \n\
	<Enter>:	get_focus(control_panel) 

!	<Enter>:	display-caret(on) \n\
!	<Leave>:	display-caret(off) \n
!
Minitel*replay_speed_label*label:	Vitesse du lecture (0->9) ....
Minitel*rom_label*label:		Id Rom (3 car.) ..............
Minitel*ram1_label*label:		Id Ram 1 (0->20 car.) ........
Minitel*ram2_label*label:		Id Ram 2 (0->20 car.) ........
Minitel*servername_label*label:	Nom des serveurs (0->256 car.)
Minitel*user_label*label:		Niveau utilisateur (0->9) ....
Minitel*init_str_label*label:		Chaine d\'init.(0->255 car.) ..
!
Minitel*clav_etend_label*label:	Clavier etendu
Minitel*clav_etend_val*translations: #override \n\
	<Btn1Down>,<Btn1Up>:	toggle()control_notify(c) \n\
	<Enter>:		highlight(Always) \n\
	<Leave>:		highlight(Always)
!
Minitel*c0_label*label:	Clavier CSI/C0
Minitel*c0_val*translations: #override \n\
	<Btn1Down>,<Btn1Up>:	toggle()control_notify(0)
!
Minitel*min_maj_label*label:		Majuscules/Minuscules
Minitel*min_maj_val*translations: #override \n\
	<Btn1Down>,<Btn1Up>:	toggle()control_notify(m)
!
Minitel*masque_label*label:		Masquage/Demasquage
Minitel*masque_val*translations: #override \n\
	<Btn1Down>,<Btn1Up>:	toggle()control_notify(M)
!
Minitel*rouleau_label*label:		Mode page/rouleau
Minitel*rouleau_val*translations: #override \n\
	<Btn1Down>,<Btn1Up>:	toggle()control_notify(r)
!
Minitel*pad_x3_label*label:		Compatibilite PAD-X3
Minitel*pad_x3_val*translations: #override \n\
	<Btn1Down>,<Btn1Up>:	toggle()control_notify(x)
!
Minitel*scroll_label*label:		Scrolling rapide
Minitel*scroll_val*translations: #override \n\
	<Btn1Down>,<Btn1Up>:	toggle()control_notify(l)
!
Minitel*annexe_label*label:		Bouttons annexes
Minitel*annexe_val*translations: #override \n\
	<Btn1Down>,<Btn1Up>:	toggle()control_notify(a)
!
Minitel*smooth_label*label:		Affichage fluidifie
Minitel*smooth_val*translations: #override \n\
	<Btn1Down>,<Btn1Up>:	toggle()control_notify(h)
!
Minitel*log_label*label:		Popup de la fenetre Log
Minitel*log_val*translations: #override \n\
	<Btn1Down>,<Btn1Up>:	toggle()control_notify(L)
!
!
! 		Annexe buttons box
!
Minitel*annexe.defaultDistance:	10
Minitel*annexe.borderWidth:		0
!
Minitel*annexe*Command.width:			100
Minitel*annexe*connexionFin_button*width:	115
Minitel*annexe*Command*horizDistance:		20
Minitel*annexe*connexionFin_button*horizDistance:	35
Minitel*annexe*sommaire_button*horizDistance:	10
Minitel*annexe*guide_button*horizDistance:	10
Minitel*annexe*up_button*horizDistance:	10
!
Minitel*sommaire_button.label:		Sommaire
Minitel*annulation_button.label:	Annulation
Minitel*annulation_button*fromHoriz:	sommaire_button
Minitel*retour_button.label:		Retour
Minitel*retour_button*fromHoriz:	annulation_button
Minitel*repetition_button.label:	Repetition
Minitel*repetition_button*fromHoriz:	retour_button
Minitel*guide_button.label:		Guide
Minitel*guide_button*fromVert:		sommaire_button
Minitel*correction_button.label:	Correction
Minitel*correction_button*fromHoriz:	sommaire_button
Minitel*correction_button*fromVert:	sommaire_button
Minitel*suite_button.label:		Suite
Minitel*suite_button*fromHoriz:	annulation_button
Minitel*suite_button*fromVert:		sommaire_button
Minitel*envoi_button.label:		Envoi
Minitel*envoi_button*fromHoriz:	retour_button
Minitel*envoi_button*fromVert:		sommaire_button
Minitel*connexionFin_button.label:	Connexion Fin
Minitel*connexionFin_button*fromHoriz:	repetition_button
Minitel*connexionFin_button*vertDistance:	25

Minitel*annexe*up_button*width:	50
Minitel*up_button*fromVert:		guide_button
Minitel*annexe*down_button*width:	50
Minitel*down_button*fromVert:		guide_button
Minitel*down_button*fromHoriz:		up_button
Minitel*annexe*left_button*width:	50
Minitel*left_button*fromVert:		guide_button
Minitel*left_button*fromHoriz:		down_button
Minitel*annexe*right_button*width:	50
Minitel*right_button*fromVert:		guide_button
Minitel*right_button*fromHoriz:	left_button
Minitel*annexe*return_button*width:	50
Minitel*return_button*fromVert:	guide_button
Minitel*return_button*fromHoriz:	right_button
Minitel*annexe*aide_button*fromVert:	guide_button
Minitel*annexe*aide_button*fromHoriz:	return_button
Minitel*annexe*aide_button*horizDistance:	25

Minitel*up_button*translations:	#override \n\
	None<Btn1Up>:		annexe_button(0) unset() \n\
	!Shift<Btn1Up>:		annexe_button(1) unset() \n\
	!Ctrl<Btn1Up>:		annexe_button(2) unset()

Minitel*down_button*translations:	#override \n\
	None<Btn1Up>:		annexe_button(3) unset() \n\
	!Shift<Btn1Up>:		annexe_button(4) unset() \n\
	!Ctrl<Btn1Up>:		annexe_button(5) unset()

Minitel*left_button*translations:	#override \n\
	None<Btn1Up>:		annexe_button(6) unset() \n\
	!Shift<Btn1Up>:		annexe_button(7) unset() \n\
	!Ctrl<Btn1Up>:		annexe_button(8) unset()

Minitel*right_button*translations:	#override \n\
	None<Btn1Up>:		annexe_button(9)  unset() \n\
	!Shift<Btn1Up>:		annexe_button(10) unset() \n\
	!Ctrl<Btn1Up>:		annexe_button(11) unset()

Minitel*return_button*translations:	#override \n\
	None<Btn1Up>:		annexe_button(12) unset() \n\
	!Shift<Btn1Up>:		annexe_button(13) unset() \n\
	!Ctrl<Btn1Up>:		annexe_button(14) unset()



!
!
!
!	X25 panel
!
!
Minitel*pop_x25*allowShellResize:		True
Minitel*pop_x25.title:				Appel X25
Minitel*pop_x25.label:				Appel X25
Minitel*pop_x25*iconName:			AppelX25
!
Minitel*x25_panel*resizable:			True
Minitel*x25_panel*left:			ChainLeft
Minitel*x25_panel*right:			ChainLeft
Minitel*x25_panel*top:				ChainTop
Minitel*x25_panel*bottom:			ChainTop
Minitel*x25_panel*Toggle*horizDistance:	5
Minitel*x25_panel*Text*horizDistance:		100
Minitel*x25_panel*vertDistance:		10
!
Minitel*ok_x25*label:		Ok
Minitel*ok_x25*Accelerators:	#override\n\
	<Key>Return:		set() call_callback( ) notify() unset()
!
Minitel*cancel_x25*label:		Annuler
Minitel*cancel_x25*Accelerators:	#override\n\
	<Key>Escape:		set()notify()unset()
!
Minitel*x25_panel*Label.borderWidth:	0
!
Minitel*x25_panel*Text*width:		10
Minitel*x25_panel*Text*horizDistance:	230
Minitel*x25_panel*Text*wrap:		never
Minitel*x25_panel*Text*resize:		width
Minitel*x25_panel*Text*editType:	edit
Minitel*x25_panel*Text*width:		10
Minitel*x25_panel*Text*displayCaret:	False
Minitel*x25_panel*Text*translations: #override\n\
	Ctrl<Key>M:	no-op() \n\
	Ctrl<Key>N:	no-op() \n\
	Ctrl<Key>O:	no-op() \n\
	Ctrl<Key>Y:	no-op() \n\
	Ctrl<Key>J:	no-op() \n\
	<Key>Return:	no-op() \n\
	<Key>Linefeed:	no-op() \n\
	<Key>Down:	no-op() \n\
	<Key>Up:	no-op() \n\
	<FocusIn>:	display-caret(on) \n\
	<FocusOut>:	display-caret(off) \n\
	<Enter>:	get_focus(x25_panel) 

!
Minitel*profileButton*translations: #override \n\
	<BtnDown>:	 XawPositionSimpleMenu(menuProfile) MenuPopup(menuProfile) \n\
	Mod1<BtnDown>:	 XawPositionSimpleMenu(menuProfile) MenuPopup(menuProfile) \n\
	Mod2<BtnDown>:	 XawPositionSimpleMenu(menuProfile) MenuPopup(menuProfile) \n\
	Mod3<BtnDown>:	 XawPositionSimpleMenu(menuProfile) MenuPopup(menuProfile) \n\
	Mod4<BtnDown>:	 XawPositionSimpleMenu(menuProfile) MenuPopup(menuProfile) \n\
	Lock<BtnDown>:	 XawPositionSimpleMenu(menuProfile) MenuPopup(menuProfile)
Minitel*transcodeButton*translations: #override \n\
	<BtnDown>:	 XawPositionSimpleMenu(menuTranscode) MenuPopup(menuTranscode)\n\
	Mod1<BtnDown>:	 XawPositionSimpleMenu(menuTranscode) MenuPopup(menuTranscode)\n\
	Mod2<BtnDown>:	 XawPositionSimpleMenu(menuTranscode) MenuPopup(menuTranscode)\n\
	Mod3<BtnDown>:	 XawPositionSimpleMenu(menuTranscode) MenuPopup(menuTranscode)\n\
	Mod4<BtnDown>:	 XawPositionSimpleMenu(menuTranscode) MenuPopup(menuTranscode)\n\
	Lock<BtnDown>:	 XawPositionSimpleMenu(menuTranscode) MenuPopup(menuTranscode)
!
!
Minitel*ok_x25*horizDistance:	30
!Minitel*ok_x25*fromHoriz:	
!
Minitel*cancel_x25*horizDistance:	30
Minitel*cancel_x25*fromHoriz:		ok_x25
!
Minitel*x25_panel.aide_button*horizDistance:	30
Minitel*x25_panel.aide_button*fromHoriz:	cancel_x25
!
Minitel*x25_panel*Toggle*borderWidth:	0
Minitel*x25_panel*Toggle*highlightThickness:	1
Minitel*x25_panel*Toggle*internalHeight:	1
Minitel*x25_panel*Toggle*internalWidth:	1
!
Minitel*x121_addr_label*vertDistance:		10
Minitel*x121_addr_label*fromVert:		ok_x25
Minitel*x121_addr_val*vertDistance:		10
Minitel*x121_addr_val*fromVert:		ok_x25
!
Minitel*profileButton*vertDistance:		10
Minitel*profileButton*fromVert:		passwd_label
Minitel*transcodeButton*vertDistance:		10
Minitel*transcodeButton*fromVert:		profileButton
!
!
Minitel*x25_panel*x121_addr_val*editType:		edit
Minitel*x25_panel*data_cpl_val*editType:		edit
Minitel*x25_panel*passwd_val*editType:		edit
!
Minitel*x121_addr_label*label:		Adresse X25 (9->15 car.)
Minitel*data_cpl_label*label:		Donnees Supl. (0->12 car.)
Minitel*passwd_label*label:		Mot de Passe  (0->12 car.)
Minitel*passwd_val*echo:		false
!
!Minitel*profileButton*cursor:	based_arrow_down
Minitel*transcTransp*label:		Sans transcodage
Minitel*transcISO2022*label:		Transcodage ISO 2022
Minitel*transcVdx*label:		Transcodage Videotex
!
Minitel*profilePad1*label:		Profile PAD 1 ASCII Echo
Minitel*profilePad2*label:		Profile PAD 2 ASCII Direct
Minitel*profileTeletel*label:		Profile Teletel
!
Minitel*possibl_label*sensitive:	false
Minitel*possibl_val*sensitive:		false
Minitel*fast_select_label*sensitive:	false
Minitel*fast_select_val*sensitive:	false
Minitel*possibl_label*label:	Accepte Cmd Possibilite
Minitel*possibl_val*translations: #override \n\
	<Btn1Down>,<Btn1Up>:	toggle() notify()
!
Minitel*fast_select_label*label:	Accepte FastSelect
Minitel*fast_select_val*translations: #override \n\
	<Btn1Down>,<Btn1Up>:	toggle() notify()
!
!
!
!
!
!	Status line
!
Minitel*status_line.edit:		False
Minitel*status_line.displayCaret:	False
Minitel*status_line.width:		550
Minitel*status_line.borderWidth:	0
Minitel*status_line*font:	-*-times-bold-r-normal--14-*-75-75-*-*-iso8859-1
Minitel*status_line.string: 	Test
Minitel*status_line.resize:	width
!
!Minitel*status_btn*fromHoriz:		status_line
Minitel*status_btn*horizDistance:	573
Minitel*status_btn*Label:		Annuler
Minitel*status_btn*sensitive:		false
!
!
!		General Help buttons
!
Minitel*aide_button.label:		Aide
!
!
!		Menu Bar Help button
!
Minitel*menu_bar.aide_button.borderWidth:	1
Minitel*menu_bar.aide_button*fromHoriz:	plus_button
Minitel*menu_bar.aide_button*horizDistance:	25
!
!
!		Help popup window definitions
!
Minitel*win_aide*allowShellResize:		False
Minitel*win_aide.label:			Aide
Minitel*win_aide.title:			Aide
Minitel*aide_window.label.horizDistance:	170
Minitel*aide_window.label:			Aide
!Minitel*aide_window.title:			Aide
Minitel*aide_window*iconName:			Aide
!There must have a value in *aide_window.value: 
Minitel*aide_window.value:			MINITEL_LIB_PATH/minitel.aide
Minitel*aide_window.value*borderWidth:		1
Minitel*aide_window.value*editType:		read
Minitel*aide_window.value*displayCaret:	yes
Minitel*aide_window.value*displayNonprinting:	no
Minitel*aide_window.value*translations:	#override \n\
	Ctrl<Key>Up:		previous-page()\n\
	<Key>Up:		previous-line()\n\
	Ctrl<Key>Down:		next-page()\n\
	<Key>Down:		next-line()\n\
	Ctrl<Key>Right:		end-of-line()\n\
	<Key>Right:		forward-word()\n\
	Ctrl<Key>Left:		beginning-of-line()\n\
	<Key>Left:		backward-word()\n\
	<Key>KP_9:		previous-page()\n\
	<Key>KP_3:		next-page()\n\
	Ctrl<Key>KP_9:		end-of-file()\n\
	Ctrl<Key>KP_3:		beginning-of-file()\n\
	<Key>Home:		end-of-file()\n\
	<Key>End:		beginning-of-file()\n\
	<Btn1Down>:	select-start()\n\
	<Btn1Motion>:	extend-adjust() \n\
	<Btn1Up>:	extend-end(PRIMARY,CLIPBOARD,BUFFER0) \n\
	<Btn3Down>:	extend-start() \n\
	<Btn3Motion>:	extend-adjust() \n\
	<Btn3Up>:	extend-end(PRIMARY,CLIPBOARD,BUFFER0) 
!Minitel*aide_window*value.resize:		never
!Minitel*aide_window*value.scrollHorizontal:	whenNeeded
!Minitel*aide_window*value.scrollVertical:	always
Minitel*aide_window.value*font: -*-courier-medium-r-normal-*-14-*-75-75-*-*-iso8859-1
Minitel*aide_window.value*useStringInPlace:	false
Minitel*aide_window.aide_cancel*label:		OK
Minitel*aide_window.aide_cancel*horizDistance: 40
Minitel*aide_window.Text*wrap:			word
Minitel*aide_window.Text*resize:		never
Minitel*aide_window.Text.width:		500
Minitel*aide_window.Text.height:		500
Minitel*aide_window.?.resizable:		False
Minitel*aide_window.label.top:			ChainTop
Minitel*aide_window.label.bottom:		ChainTop
Minitel*aide_window.value.top:			ChainTop
Minitel*aide_window.value.bottom:		ChainBottom
Minitel*aide_window.aide_cancel.top:		ChainBottom
Minitel*aide_window.aide_cancel.bottom:	ChainBottom
!

