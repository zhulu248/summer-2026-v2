/*

Query 6: Suggest Friends (16 points)

Public: 8 points • Private: 8 points

Query 6 asks you to suggest possible unrealized Fakebook friendships in a different way. 
We will pass a single integer argument, num, to the query function; 
you should return the top num pairs of Fakebook users with the most mutual friends who are not friends themselves. 
If there are fewer than num pairs, then you should return only those available pairs.

A mutual friend is one such that A is friends with B and B is friends with C, in which case B is a mutual friend of A and C. 
The IDs, first names, and last names of the two users who share a mutual friend should be returned; 
list the user with the smaller ID first and larger ID second within the pair and rank the pairs in descending order 
by the number of mutual friends. In the event of a tie between pairs, 
list the pair with the smaller first ID before the pair with the larger first ID; if pairs are still tied, 
list the pair with the smaller second ID before the pair with the larger second ID.

For each pair of users you report, you should also list the IDs, first names, and last names of all their mutual friends. 
List the mutual friends in ascending order by ID.

Hint: Remember that the friends table contains one direction of user IDs for each friendship. 
Consider creating a bidirectional friendship view.

*/

-- Step 1: Creating the bidirectional friendship view with 
CREATE VIEW bi_friendship AS 
SELECT p1.user1_id AS person1, p1.user2_id AS person2
FROM Public_Friends p1 
UNION ALL 
SELECT p2.user2_id AS person1, p2.user1_id AS person2
FROM Public_Friends p2; 

-- Step 2: Finding all the pairs that share a mutual friend (person1 < person2)
CREATE VIEW possible_pairs AS
SELECT LEAST(b1.person1, b2.person1) AS person1, GREATEST(b1.person1, b2.person1) AS person2, b1.person2 AS mutual_friend
FROM bi_friendship b1 
JOIN bi_friendship b2 
ON b1.person2 = b2.person2 AND b1.person1 < b2.person1;


-- Step 3: Creating a view for pre-existing friends 
CREATE VIEW already_friends AS
SELECT p.person1, p.person2, p.mutual_friend 
FROM possible_pairs p 
JOIN Public_Friends f 
ON p.person1 = f.user1_id AND p.person2 = f.user2_id; 

-- Use EXCEPT to remove all of the pairs that were already friends
CREATE VIEW pairs AS 
SELECT p.person1, p.person2, p.mutual_friend
FROM possible_pairs 
EXCEPT 
SELECT a.person1, a.person2, a.mutual_friend 
FROM already_friends a; 

-- Returns the pairs with the most mutual friends in descending order
SELECT person1, person2, COUNT(*) AS mutual_friend_count 
FROM pairs 
GROUP BY person1, person2 
ORDER BY COUNT(*) DESC, person1 ASC, person2 ASC;


-- This takes the pair (u1, u2) and returns the mutual friends in order of ascending ID 
-- IDs, first names, and last names of all their mutual friends.
SELECT p.mutual_friend, u.first_name, u.last_name
FROM pairs p 
JOIN Public_Users u
ON p.mutual_friend = u.user_id
WHERE p.person1 = u1 AND p.person2 = u2 
ORDER BY p.mutual_friend ASC;
