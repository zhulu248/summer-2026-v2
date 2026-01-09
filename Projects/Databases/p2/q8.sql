/*

Query 8: Oldest and Youngest Friends (12 points)

Public: 6 points • Private: 6 points

Query 8 asks you to identify the oldest and youngest friend of a particular Fakebook user. 
We will pass a single integer argument, userID, to the query function; you should return the ID, first name, 
and last name of the oldest and youngest friend of the Fakebook user with that ID. 
Notice that you should not type convert the date, month and year fields using TO_DATE; instead, 
order them just as they are (numbers). If two friends of the user passed as the argument are born on the exact same date, 
report the one with the larger user ID. You can assume that the user with the specified ID has at least 1 Fakebook friend.

*/

-- Creating a view that finds all of the friends for that particular Fakebook user

-- say userID is the parameter
CREATE VIEW all_friends AS 
SELECT u1.userID, u1.first_name, u1.last_name, u1.year_of_birth, u1.month_of_birth, u1.day_of_birth
FROM Public_Users u1 
JOIN Friends f1 
ON userID = f1.user1_id AND u1.userID = f1.user2_id 
UNION 
SELECT u2.userID, u2.first_name, u2.last_name, u2.year_of_birth, u2.month_of_birth, u2.day_of_birth
FROM Public_Users u2 
JOIN Friends f2 
ON u2.user_id = f2.user1_id AND userID = f2.user2_id;


-- FINDING THE OLDEST FRIEND
-- Take the first thing in the list
SELECT userID, first_name, last_name
FROM all_friends A 
ORDER BY year_of_birth ASC, month_of_birth ASC, day_of_birth ASC, userID DESC;

-- FINDING THE YOUNGEST FRIEND
-- Take the first thing in the list
SELECT userID, first_name, last_name
FROM all_friends A 
ORDER BY year_of_birth DESC, month_of_birth DESC, day_of_birth DESC, userID DESC;


DROP VIEW all_friends;