#include <iostream>
#include <string>
#include <cstdlib>

std::string get_name()
{
	const char* query = std::getenv("QUERY_STRING");
	if (!query) return "Webserv User";

	std::string qs(query);
	size_t pos = qs.find("name=");
	if (pos == std::string::npos) return "Webserv User";

	std::string name = qs.substr(pos + 5);
	return (name.empty() ? "Webserv User" : name);
}

int main(void)
{
	std::string name = get_name();

	std::cout << "Content-Type: text/html\r\n\r\n";
	std::cout << "<!DOCTYPE html>\n"
				<< "<html lang=\"en\">\n"
				<< "<head><meta charset=\"UTF-8\"><title>CGI Test</title></head>\n"
				<< "<body>\n"
				<< "<h1>Hello, " << name << "!</h1>\n"
				<< "<p>This is a test response from CGI script (C++).</p>\n"
				<< "<a href=\"/\">Back to index</a>\n"
				<< "</body></html>\n";

	return (0);
}
