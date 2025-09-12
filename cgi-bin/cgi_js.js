#!/usr/bin/env node

function getName()
{
	const query = process.env.QUERY_STRING || "";
	const params = new URLSearchParams(query);
	return params.get("name") || "Webserv User";
}

const name = getName();

console.log("Content-Type: text/html");
console.log(); // Blank line required

console.log(`<!DOCTYPE html>
<html lang="en">
<head>
	<meta charset="UTF-8">
	<title>CGI Test</title>
</head>
<body>
	<h1>Hello, ${name}!</h1>
	<p>This is a test response from CGI script (Node.js).</p>
	<a href="/">Back to index</a>
</body>
</html>`);
