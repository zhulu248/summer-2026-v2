#include "Join.hpp"

#include <vector>

using namespace std;

/*
 * Input: Disk, Memory, Disk page ids for left relation, Disk page ids for right relation
 * Output: Vector of Buckets of size (MEM_SIZE_IN_PAGE - 1) after partition
 */
vector<Bucket> partition(Disk* disk, Mem* mem, pair<uint, uint> left_rel,
                         pair<uint, uint> right_rel) {
	// TODO: implement partition phase
	vector<Bucket> partitions(0, Bucket(disk)); // placeholder
	
	// Resize partitions to (MEM_SIZE_IN_PAGE - 1)
	partitions.resize(MEM_SIZE_IN_PAGE - 1, Bucket(disk));

	// Page 0 in mem is the input page

	// Reset Memory before thr left_rel
	mem->reset();

	// Partition left_rel
	for(uint i = left_rel.first; i < left_rel.second; i++){
		mem->loadFromDisk(disk, i, 0);

		// This points to the page that is currently in the input buffer
		Page* input = mem->mem_page(0);

		// Iterate through each record
		for(uint j = 0; j < input->size(); j++){

			// Get the record
			Record rec = input->get_record(j);

			// Get the partition index
			uint partition_id = rec.partition_hash() % (MEM_SIZE_IN_PAGE - 1);

			// Get the bucket index (+1) is for skipping past the input memory page at 0
			uint mem_page_id = partition_id + 1;

			// Find the page that you should write to
			Page* output = mem->mem_page(mem_page_id);

			// Find out if mem_page is full, if it is flush to disk
			if(output->full()){

				uint disk_page_id = mem->flushToDisk(disk, mem_page_id);
				partitions[partition_id].add_left_rel_page(disk_page_id);
			}

			// Add the relation to the output page
			output->loadRecord(rec);

		}
	}

	// If there are any remaining relations flush them to disk
	for(uint i = 1; i < MEM_SIZE_IN_PAGE; i++){
		Page* output = mem->mem_page(i);

		if(!output->empty()){
			uint disk_page_id = mem->flushToDisk(disk, i);
			uint partition_id = i - 1;
			partitions[partition_id].add_left_rel_page(disk_page_id);
		}
	}

	// Reset Memory before the right_rel
	mem->reset();

	// Partition right_rel
	for(uint i = right_rel.first; i < right_rel.second; i++){
		mem->loadFromDisk(disk, i, 0);

		// This points to the page that is currently in the input buffer
		Page* input = mem->mem_page(0);

		// Iterate through each record
		for(uint j = 0; j < input->size(); j++){

			// Get the record
			Record rec = input->get_record(j);

			// Get the partition index
			uint partition_id = rec.partition_hash() % (MEM_SIZE_IN_PAGE - 1);

			// Get the bucket index (+1) is for skipping past the input memory page at 0
			uint mem_page_id = partition_id + 1;

			// Find the page that you should write to
			Page* output = mem->mem_page(mem_page_id);

			// Find out if mem_page is full, if it is flush to disk
			if(output->full()){

				uint disk_page_id = mem->flushToDisk(disk, mem_page_id);
				partitions[partition_id].add_right_rel_page(disk_page_id);
			}

			// Add the relation to the output page
			output->loadRecord(rec);

		}
	}

	// If there are any remaining relations flush them to disk
	for(uint i = 1; i < MEM_SIZE_IN_PAGE; i++){
		Page* output = mem->mem_page(i);

		if(!output->empty()){
			uint disk_page_id = mem->flushToDisk(disk, i);
			uint partition_id = i - 1;
			partitions[partition_id].add_right_rel_page(disk_page_id);
		}
	}

	return partitions;
}

/*
 * Input: Disk, Memory, Vector of Buckets after partition
 * Output: Vector of disk page ids for join result
 */
vector<uint> probe(Disk* disk, Mem* mem, vector<Bucket>& partitions) {
	// TODO: implement probe phase
	vector<uint> disk_pages; // placeholder

	// Page 0 in physical mem is reserved for reading in the input
	// Page MEM_SIZE_IN_PAGE - 1 is reserved for the output

	for(size_t i = 0; i < partitions.size(); i++){

		// Reset the memory pages used to hold the hash table
		for(uint j = 0; j < MEM_SIZE_IN_PAGE - 1; j++){
			Page* clean_page = mem->mem_page(j);
			clean_page->reset();
		}

		// This is the bucket being probed
		Bucket B = partitions[i];

		// Find out which relation is larger
		uint left_num = partitions[i].num_left_rel_record;
		uint right_num = partitions[i].num_right_rel_record;

		if(left_num <= right_num)		
		{	
			// Get the vector of used disk pages
			std::vector<uint> left_rel = B.get_left_rel();

			// Iterate through each disk page in the smaller side's bucket
			for(size_t j = 0; j < left_rel.size(); j++){

				// Load in the page to memory at input page
				mem->loadFromDisk(disk, left_rel[j], 0);

				// Get the input page
				Page* input = mem->mem_page(0);

				// Iterate through each record
				for(uint k = 0; k < input->size(); k++){

					// Get the record
					Record rec = input->get_record(k);

					// Get the bucket id
					uint bucket_id = rec.probe_hash() % (MEM_SIZE_IN_PAGE - 2);

					// Get the memory page to put the relation in (+1) 
					uint bucket_page_id = bucket_id + 1;

					// Get the hash table page 
					Page* hash_page = mem->mem_page(bucket_page_id);

					// Load the record to the hash page
					hash_page->loadRecord(rec);

				}
			}
			
			
			// Probe using the larger relation

			// Get the vector of the right disk pages
			std::vector<uint> right_rel = B.get_right_rel();

			// Iterate through each disk page in the larger side's bucket
			for(size_t j = 0; j < right_rel.size(); j++){

				// Load in the page to memory at input page
				mem->loadFromDisk(disk, right_rel[j], 0);

				// Get the input page
				Page* input = mem->mem_page(0);

				// Iterate through each record
				for(uint k = 0; k < input->size(); k++){

					// Get the record
					Record rec = input->get_record(k);

					// Get the bucket id
					uint bucket_id = rec.probe_hash() % (MEM_SIZE_IN_PAGE - 2);

					// Get the memory page to put the relation in (+1) 
					uint bucket_page_id = bucket_id + 1;

					// Get the hash table page 
					Page* hash_page = mem->mem_page(bucket_page_id);

					for(uint l = 0; l < hash_page->size(); l++){

						Record h_rec = hash_page->get_record(l);

						if(rec.probe_hash() != h_rec.probe_hash()){
							continue;
						}

						// The keys match
						if(rec == h_rec){

							// Get the output page
							Page* output = mem->mem_page(MEM_SIZE_IN_PAGE - 1);

							// Check if the output page is full
							if(output->full()){
								uint output_id = mem->flushToDisk(disk, MEM_SIZE_IN_PAGE - 1);
								disk_pages.push_back(output_id);
							}

							output->loadPair(h_rec, rec);
						}

					}

				}
			}

		} else {

			// Get the vector of used disk pages
			std::vector<uint> right_rel = B.get_right_rel();

			// Iterate through each disk page in the smaller side's bucket
			for(size_t j = 0; j < right_rel.size(); j++){

				// Load in the page to memory at input page
				mem->loadFromDisk(disk, right_rel[j], 0);

				// Get the input page
				Page* input = mem->mem_page(0);

				// Iterate through each record
				for(uint k = 0; k < input->size(); k++){

					// Get the record
					Record rec = input->get_record(k);

					// Get the bucket id
					uint bucket_id = rec.probe_hash() % (MEM_SIZE_IN_PAGE - 2);

					// Get the memory page to put the relation in (+1) 
					uint bucket_page_id = bucket_id + 1;

					// Get the hash table page 
					Page* hash_page = mem->mem_page(bucket_page_id);

					// Load the record to the hash page
					hash_page->loadRecord(rec);

				}
			}
			
			
			// Probe using the larger relation

			// Get the vector of the right disk pages
			std::vector<uint> left_rel = B.get_left_rel();

			// Iterate through each disk page in the larger side's bucket
			for(size_t j = 0; j < left_rel.size(); j++){

				// Load in the page to memory at input page
				mem->loadFromDisk(disk, left_rel[j], 0);

				// Get the input page
				Page* input = mem->mem_page(0);

				// Iterate through each record
				for(uint k = 0; k < input->size(); k++){

					// Get the record
					Record rec = input->get_record(k);

					// Get the bucket id
					uint bucket_id = rec.probe_hash() % (MEM_SIZE_IN_PAGE - 2);

					// Get the memory page to put the relation in (+1) 
					uint bucket_page_id = bucket_id + 1;

					// Get the hash table page 
					Page* hash_page = mem->mem_page(bucket_page_id);

					for(uint l = 0; l < hash_page->size(); l++){

						Record h_rec = hash_page->get_record(l);

						if(rec.probe_hash() != h_rec.probe_hash()){
							continue;
						}

						// The keys match
						if(rec == h_rec){

							// Get the output page
							Page* output = mem->mem_page(MEM_SIZE_IN_PAGE - 1);

							// Check if the output page is full
							if(output->full()){
								uint output_id = mem->flushToDisk(disk, MEM_SIZE_IN_PAGE - 1);
								disk_pages.push_back(output_id);
							}

							output->loadPair(rec, h_rec);
						}

					}

				}

			}

		}
	}

	// This is to check that there are still some joined records that have not been sent to disk yet
	Page* output = mem->mem_page(MEM_SIZE_IN_PAGE - 1);
	if(!output->empty()){
		uint output_id = mem->flushToDisk(disk, MEM_SIZE_IN_PAGE - 1);
		disk_pages.push_back(output_id);
	}

	return disk_pages;
}
