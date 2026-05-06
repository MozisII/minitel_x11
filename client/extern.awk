BEGIN			{start=0; macro=0; skeep=0}
/insert_extern/,/end_extern/	{print $0; next}
/^#[\t ]*if/			{print $0; next}
/^#[\t ]*else/			{print $0; next}
/^#[\t ]*elif/			{print $0; next}
/^#[\t ]*end/			{print $0; next}
/^#[\t ]*include/		{print $0; next}

/start_of_extern/	{start=1;next}
/end_of_extern/		{start=0;exit}
start ==0		{next}


/^#.*\\$/		{macro=1;next}
/^#.*/			{macro=1;next}
(/.*\\$/ && macro!=0)	{next}
macro!=0		{macro=0;next}

/^extern.*/		{next}
/^static.*/		{next}

/^.+[ \t].+[ \t].+[ \t]=.*;.*/	{printf("extern %s %s	%s;\n",$1,$2,$3);next}
/^.+=.*;.*/		{printf("extern %s	%s;\n",$1,$2);next}
/^.+=/ 			{printf("extern %s	%s;\n",$1,$2)}
/\{/,/\};/ 		{if (skeep!=0) print $0;next}

/^[\t ]+.*[;,]*[ \t]*$/	{print $0;next}

/^..*,[ \t]*$/ 		{print "extern",$0;next}

/^.+;/ 			{print "extern",$0;next}

/\/\*/,/\/\*/		{next}

/^.*$/
