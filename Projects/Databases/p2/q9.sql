/*

Query 9: Potential Siblings (12 points)

Public: 6 points • Private: 6 points

Query 9 asks you to identify pairs of Fakebook users that might be siblings. Two users might be siblings if they meet each of the following criteria:

The two users have the same last name
The two users have the same hometown
The two users are friends
The difference in the two users’ birth years is strictly less than 10 years
Each pair should be reported with the smaller user ID first and the larger user ID second. 
The smaller ID should be used to order pairs relative to one another (smaller smaller ID first); 
the larger ID should be used to break ties (smaller larger ID first).

*/

-- create a view that identifies potential siblings but does not order the pairings 
CREATE VIEW potential_pairings AS
SELECT DISTINCT u1.user_ID AS user1_id, u2.user_ID AS user2_id
FROM Public_Users u1 
JOIN Public_User_Hometown_Cities h1
ON u1.user_ID = h1.user_ID
JOIN Public_User_Hometown_Cities h2 
ON h1.hometown_city_id = h2.hometown_city_id
JOIN Public_Users u2 
ON u2.user_ID = h2.user_ID AND u1.last_name = u2.last_name
JOIN Public_Friends f 
ON (u1.user_ID = f.user1_id AND u2.user_ID = f.user2_id) OR (u2.user_ID = f.user1_id AND u1.user_ID = f.user2_id)
WHERE u1.user_ID < u2.user_ID AND ABS(u1.year_of_birth - u2.year_of_birth) < 10;       

-- This gives the list of potential siblings, correctly ordered
SELECT p.user1_id AS sibling1_ID, p.user2_id AS sibling2_ID
FROM potential_pairings p
ORDER BY sibling1_ID ASC, sibling2_ID ASC;

DROP VIEW potential_pairings;