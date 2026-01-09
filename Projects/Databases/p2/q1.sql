/*

Query 1: First Names (12 points)

Public: 6 points • Private: 6 points

Query 1 asks you to identify information about Fakebook users’ first names.

We’d like to know the longest and shortest first names by length. 
If there are ties between multiple names, report all tied names in alphabetical order.
We’d also like to know what first name(s) are the most common and how many users have that first name. 
If there are ties, report all tied names in alphabetical order.
Hint: You may consider using the LENGTH() operation in SQL. 
Remember that you are allowed to execute multiple SQL statements in one query.

*/


-- Finding the first names with the max length and sorting them alphabetically
SELECT DISTINCT u1.first_name 
FROM Public_Users u1
WHERE LENGTH(u1.first_name) = (SELECT MAX(LENGTH(u2.first_name)) FROM Public_Users u2)
ORDER BY u1.first_name ASC;

-- Finding the first names with the max length and sorting them alphabetically
SELECT DISTINCT u1.first_name
FROM Public_Users u1
WHERE LENGTH(u1.first_name) = (SELECT MIN(LENGTH(u2.first_name)) FROM Public_Users u2)
ORDER BY u1.first_name ASC;

-- Finding the most common first names 
SELECT u1.first_name
FROM Public_Users u1
GROUP BY u1.first_name 
HAVING COUNT(*) = (SELECT MAX(name_count) FROM (SELECT COUNT(*) AS name_count FROM Public_Users u2 GROUP BY u2.first_name) AS counts)
ORDER BY u1.first_name;

-- Finding the number of people who have the most common name(s)
SELECT MAX(name_count)
FROM (SELECT COUNT(*) AS name_count FROM Public_Users GROUP BY first_name) AS counts;