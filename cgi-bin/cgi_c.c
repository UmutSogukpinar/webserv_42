#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char	*get_name()
{
	char *query = getenv("QUERY_STRING");
	if (!query) return "Webserv User";

	char *name_param = strstr(query, "name=");
	if (!name_param) return "Webserv User";

	name_param += 5; // skip "name="
	return (name_param[0] ? name_param : "Webserv User");
}

int main(void)
{
	char *name = get_name();

	printf("Content-Type: text/html\r\n\r\n");
	printf("<!DOCTYPE html>\n");
	printf("<html lang=\"en\">\n");
	printf("<head><meta charset=\"UTF-8\"><title>CGI Test</title></head>\n");
	printf("<body>\n");
	printf("<h1>Hello, %s!</h1>\n", name);
	printf("<p>This is a test response from CGI script (C).</p>\n");
	printf("<a href=\"/\">Back to index</a>\n");
	printf("</body></html>\n");

	return (0);
}
