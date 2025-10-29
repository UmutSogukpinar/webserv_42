#include "Response.hpp"

// TODO: Consider removing this, or adding it to Server.cpp
using namespace http;

Response::Response() : statusCode_(200), body_(""), reasonPhrase_("OK") {} 

Response::~Response() {}

std::string Response::build() const
{
	// TODO: Build the status line
}

void Response::setStatus(int statusCode)
{
	this->statusCode_ = statusCode;

	switch(statusCode)
	{
		// TODO: Consider doing other error codes (what do I even do lol)
		case 200: this->reasonPhrase_ = "OK"; break;

		case 301: this->reasonPhrase_ = "Moved Permanently"; break;

		case 400: this->reasonPhrase_ = "400 Bad Request"; break;

		case 500: this->reasonPhrase_ = "500 Internal Server Error"; break;
	}
}

void Response::setHeader(const std::string &key, const std::string &value)
{
	this->headers_[key] = value;
}

void Response::setBody(const std::string &body)
{
	this->body_ = body;
	this->headers_["Content-Length"] = std::to_string(body.size());
}
