/*

Query 4: Highly-Tagged Photos (14 points)

Public: 7 points • Private: 7 points

Query 4 asks you to identify the most highly-tagged photos. 
We will pass an integer argument num to the query function; 
you should return the top num photos with the most tagged users sorted 
in descending order by the number of tagged users (most tagged users first). 
If there are fewer than num photos with at least 1 tag, then you should return only those available photos. 
If more than one photo has the same number of tagged users, list the photo with the smaller ID first.

For each photo, you should report the photo’s ID, the ID of the album containing the photo, 
the photo’s Fakebook link, and the name of the album containing the photo. 
For each reported photo, you should list the ID, first name, and last name of the users tagged in that photo. 
Tagged users should be listed in ascending order by ID.

*/


-- Create a view that saves the photoID, the ID of the album, the link, the album name, and the tag_count of the photoID
CREATE VIEW photo_tag_count AS
SELECT t.photo_id, p.album_id, p.photo_link, a.album_name, COUNT(*) AS tag_count
FROM Public_Tags t 
JOIN Public_Photos p
ON t.photo_id = p.photo_id
JOIN Public_Albums a 
ON p.album_id = a.album_id
GROUP BY t.photo_id, p.album_id, p.photo_link, a.album_name;


-- Idea: You order the photos by the number of tags (desc)
SELECT photo_id, album_id, photo_link, album_name 
FROM photo_tag_count
ORDER BY tag_count DESC;

-- You then query for the users who are tagged in the photo (photoID)
SELECT u.user_id, u.first_name, u.last_name 
FROM Public_Users u 
JOIN Public_Tags t 
ON t.tag_subject_id = u.user_id
WHERE t.photo_id = photoID
ORDER BY u.user_id ASC; 

DROP VIEW photo_tag_count;