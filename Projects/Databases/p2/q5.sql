/*

Query 5: Matchmaker (16 points)

Public: 8 points • Private: 8 points

Query 5 asks you to suggest possible unrealized Fakebook friendships. 
We will pass two integer arguments, num and yearDiff to the query function; 
you should return the top num pairs of two Fakebook users who meet each of the following conditions:

The two users are the same gender
The two users are tagged in at least one common photo
The two users are not friends
The difference in the two users’ birth years is less than or equal to yearDiff
The pairs of users should be reported in (and cut-off based on) descending order by the number of 
photos in which the two users were tagged together. 
For each pair, report the IDs, first names, and last names of the two users; list the user with the smaller ID first. 
If multiple pairs of users that meet the criteria are tagged in the same number of photos, 
order the results in ascending order by the smaller user ID and then in ascending order by the larger user ID. 
If there are fewer than num pairs of users that meet the criteria, you should return only those pairs that are viable.

For each pair of users, you should also report the photos in which they were tagged together. 
The information you should report is the photo’s ID, the photo’s Fakebook link, the ID of the album containing the photo, 
and the name of the album containing the photo. List the photos in ascending order by photo ID.

*/ 

-- Creating a view that 
/* The two users are the same gender
The two users are tagged in at least one common photo
The two users are not friends
The difference in the two users’ birth years is less than or equal to yearDiff
*/


/*
The two users are the same gender
The two users are tagged in at least one common photo
The two users are not friends
The difference in the two users’ birth years is less than or equal to yearDiff
The pairs of users should be reported in (and cut-off based on) descending order by the number of 
photos in which the two users were tagged together. 
For each pair, report the IDs, first names, and last names of the two users; list the user with the smaller ID first. 
If multiple pairs of users that meet the criteria are tagged in the same number of photos, 
order the results in ascending order by the smaller user ID and then in ascending order by the larger user ID. 
If there are fewer than num pairs of users that meet the criteria, you should return only those pairs that are viable.
*/
CREATE VIEW pair_users AS 
SELECT u1.user_id AS user1_id, u1.first_name AS user1_first_name, u1.last_name AS user1_last_name, u2.user_id AS user2_id, u2.first_name AS user2_first_name, u2.last_name AS user2_last_name
FROM Public_Users u1 
JOIN Public_Tags t1 
ON t1.tag_subject_id = u1.user1_id 
JOIN Public_Tags t2 
ON t1.tag_photo_id = t2.tag_photo_id 
JOIN Public_Users u2 
ON u2.user_id <> u1.user_id AND u2.user_id = t2.tag_subject_id 
WHERE u1.gender = u2.gender AND ABS(u1.year_of_birth - u2.year_of_birth) <= yearDiff AND u1.user_id < u2.user_id;


-- This selects all the matches who fit the criteria 
SELECT p.user1_id, p.user1_first_name, p.user1_last_name, p.user2_id, p.user2_first_name, p.user2_last_name, COUNT(*) AS tag_count
FROM pair_users p 
WHERE p.user1_id, p.user2_id NOT IN (SELECT f.user1_id, f.user2_id 
                                       FROM Public_Friends f)
GROUP BY p.user1_id, p.user1_first_name, p.user1_last_name, p.user2_id, p.user2_first_name, p.user2_last_name
ORDER BY COUNT(*) DESC, p.user1_id ASC, p.user2_id ASC; 



/* 
For each pair of users, you should also report the photos in which they were tagged together. 
The information you should report is the photo’s ID, the photo’s Fakebook link, the ID of the album containing the photo, 
and the name of the album containing the photo. List the photos in ascending order by photo ID.
*/

-- CREATE VIEW that joins two tags together where the tagged photo is the same, the tag subjects are different, 
-- and the first subject id is smaller than the second subject id
CREATE VIEW tag_duo AS
SELECT t1.tag_subject_id AS user1_id, t2.tag_subject_id AS user2_id, t1.tag_photo_id, p.photo_link, p.album_id, a.album_name
FROM Public_Tags t1 
JOIN Public_Tags t2 
ON t1.tag_subject_id < t2.tag_subject_id AND t1.tag_photo_id = t2.tag_photo_id
JOIN Public_Photos p 
ON t1.tag_photo_id = p.photo_id 
JOIN Public_Albums a 
ON a.album_id = p.album_id;

-- Use tag_duo to find all the photos that the pair show up in
-- Pass in variables subject_1_id and subject_2_id  (make sure subject_1_id < subject_2_id)
SELECT tag_photo_id, photo_link, album_id, album_name
FROM tag_duo 
WHERE user1_id = subject_1_id AND user2_id = subject_2_id
ORDER BY tag_photo_id ASC; 

DROP VIEW tag_duo; 