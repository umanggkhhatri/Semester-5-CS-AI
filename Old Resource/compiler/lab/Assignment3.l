/*  Name: Krishan Kumawat
    Roll No.: 2301CS25
*/

%{
#include <bits/stdc++.h>
using namespace std;

int comment_open = 0;   // tracking if we are inside a block comment
%}

digit       [0-9]
letter      [a-zA-Z]
id          {letter}({letter}|{digit})*
number      {digit}+
ws          [ \t]+
nl          \r?\n

%%

"quit"              { cout << "Line " << yylineno << ": QUIT" << endl; }
{id}                { if (!comment_open) cout << "Line " << yylineno << ": IDENTIFIER(" << yytext << ")" << endl; }
{number}            { if (!comment_open) cout << "Line " << yylineno << ": NUMBER(" << yytext << ")" << endl; }

"+"                 { if (!comment_open) cout << "Line " << yylineno << ": PLUS" << endl; }
"-"                 { if (!comment_open) cout << "Line " << yylineno << ": MINUS" << endl; }
"*"                 { if (!comment_open) cout << "Line " << yylineno << ": MULTIPLY" << endl; }
"/"                 { if (!comment_open) cout << "Line " << yylineno << ": DIVIDE" << endl; }
"%"                 { if (!comment_open) cout << "Line " << yylineno << ": MODULO" << endl; }
"="                 { if (!comment_open) cout << "Line " << yylineno << ": ASSIGN" << endl; }

"("                 { if (!comment_open) cout << "Line " << yylineno << ": LPAREN" << endl; }
")"                 { if (!comment_open) cout << "Line " << yylineno << ": RPAREN" << endl; }

"//".*              { /* skip single-line comment */ }
"/*"                { if (comment_open) cout << "Error: Nested comments not supported at line " << yylineno << endl; 
                      else comment_open = 1; }
"*/"                { if (comment_open) comment_open = 0; 
                      else cout << "Error: Unmatched */ at line " << yylineno << endl; }

{ws}                {}
{nl}                { yylineno++; if (!comment_open) cout << "Line " << yylineno-1 << ": NEWLINE" << endl; }

.                   { if (!comment_open) cout << "Line " << yylineno << ": ERROR(" << yytext << ")" << endl; }

%%

int yywrap() {
    if (comment_open) {
        cout << "Error: Unclosed comment at EOF" << endl;
    }
    return 1;
}
